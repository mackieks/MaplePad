#include "vmu.h"
#include "settings.h"
#include "format.h"
#include "bios_icons.h"
#include "maple/maple_frame.h"
#include "maple/reply.h"
#include "board.h"
#include "hardware/flash.h"
#include "hardware/sync.h"
#include "pico/stdlib.h"
#include <assert.h>
#include <string.h>

#define PHASE_SIZE (BLOCK_SIZE / 4u)
#define FLASH_WRITE_DELAY 16u
#define MIGRATION_JOURNAL_OFFSET (FLASH_OFFSET * 10u)
#define MIGRATION_BACKUP_OFFSET (FLASH_OFFSET * 11u)
#define MIGRATION_JOURNAL_MAGIC 0x32554d56u

_Static_assert(MIGRATION_BACKUP_OFFSET + CARD_SIZE <= PICO_FLASH_SIZE_BYTES,
               "VMU migration backup exceeds target flash");
#ifdef MAPLEPAD_FLASH_SLOT
_Static_assert(MIGRATION_BACKUP_OFFSET + CARD_SIZE <= MAPLEPAD_FLASH_SLOT,
               "VMU migration backup overlaps the unified UF2's firmware slots");
#endif
_Static_assert(CARD_SIZE % FLASH_SECTOR_SIZE == 0u, "VMU image must align to flash sectors");
_Static_assert(
    CARD_SIZE / FLASH_SECTOR_SIZE == 32u, "VMU migration sector mask must cover the whole image");
_Static_assert(BLOCK_SIZE == VMU_STORAGE_BLOCK_BYTES, "VMU block size must match Maple payload");

static uint8_t memoryCard[CARD_SIZE];
static uint8_t flashSectorSnapshot[FLASH_SECTOR_SIZE] __attribute__((aligned(4)));
// shared between cores; every access outside sharedStateLock goes through __atomic
// sectorGeneration is a per-sector sequence count: core 1 makes it odd while writing
// that sector, so core 0 can copy the sector for flashing without blocking core 1
static uint32_t sectorGeneration[CARD_SIZE / FLASH_SECTOR_SIZE];
static uint32_t sectorDirty;                            // set by core 1, cleared by core 0, both under the lock
static uint32_t messagesSinceWrite = FLASH_WRITE_DELAY; // core 1 counts polls since the last VMU write
static bool detachPollsActive;                          // core 0 starts a hot-swap detach, core 1 counts it down
static uint8_t detachPollCount;                         // core 1 only, after detachPollsActive is seen

// core 0 only, but also written by the page-button interrupt
static bool pageActivationPending;
static int8_t pageChangeRequest;
static uint32_t lastPress;
static uint32_t lastReadBlockAddress = ~0u;
static uint32_t pendingReadBlockAddress = ~0u;
static spin_lock_t *sharedStateLock;
static FMemoryInfoPacket MemoryInfoPacket;
static FBlockReadResponsePacket DataPacket;

_Static_assert(sizeof(PacketMemoryInfo) == 28u, "FT1 media reply must contain seven data words");

typedef enum {
  MAPLE_BLOCK_COMPLETION_INVALID = 0,
  MAPLE_BLOCK_COMPLETION_READ,
  MAPLE_BLOCK_COMPLETION_WRITE
} MapleBlockCompletion;

typedef struct MigrationJournal {
  uint32_t magic;
  uint32_t magicInverse;
  uint32_t page;
  uint32_t sourceFormat;
  uint32_t sourceCrc;
} MigrationJournal;

_Static_assert(
    sizeof(MigrationJournal) <= FLASH_PAGE_SIZE, "VMU migration journal must fit one flash page");

static MapleBlockCompletion classifyBlockCompletion(
    uint32_t address, uint32_t lastReadAddress, uint32_t blockCount);
static bool vmuCanChangePage(void);
static void markSectorDirty(uint sector);
static uint32_t migrationCrc(const uint8_t *data, size_t length);
static void rewriteFlashSector(uint32_t offset, const uint8_t *data);
static bool flashHasNoMaplepadData(void);
static void eraseLeftoverPages(void);
static void clearMigrationJournal(void);
static void clearMigrationBackup(void);
static bool readMigrationJournal(MigrationJournal *journal);
static void writeMigrationJournal(uint32_t page, VMUImageFormat sourceFormat, uint32_t sourceCrc);
static void writeMigratedVmuPage(uint32_t page, uint32_t sectorMask);
static uint32_t prepareMigratedVmuPage(
    uint32_t page, VMUImageFormat sourceFormat, const uint8_t *source);
static bool executeBlockWrite(uint address, const uint8_t *data, uint numWords, MapleReply *reply);
static bool executeBlockComplete(uint address, uint func, MapleReply *reply);

void vmuInitSharedState(void)
{
  sharedStateLock = spin_lock_instance(spin_lock_claim_unused(true));
  lastPress = to_ms_since_boot(get_absolute_time());
}

bool vmuExecuteRequest(const MapleRequest *request, MapleReply *reply)
{
  const uint32_t function = request->function;
  const uint8_t *data = request->data;

  switch (request->header.Command) {
  case CMD_RESET_DEVICE:
    mapleReplyAck(reply, 0u);
    return true;

  case CMD_RESPOND_DEVICE_STATUS:
  case CMD_RESPOND_ALL_DEVICE_STATUS:
    return false; // host responses do not produce another reply

  case CMD_GET_MEDIA_INFO:
    if (request->dataLength < 8u) {
      return false;
    }

    if (function == FUNC_MEMORY_CARD) {
      reply->frame = (uint8_t *)&MemoryInfoPacket;
      reply->length = sizeof(MemoryInfoPacket);
      return true;
    }

    return false;

  case CMD_BLOCK_READ:
    if (request->dataLength < 8u) {
      return false;
    }

    if (function != FUNC_MEMORY_CARD) {
      return false;
    }

    lastReadBlockAddress = ~0u;
    const uint32_t address = mapleFrameReadLe32(data + 4u);
    const uint32_t phase = (address >> 16) & 0xffu;
    const uint32_t block = address & 0xffu;
    assert(phase == 0u);
    const uint32_t offset = block * BLOCK_SIZE + phase * PHASE_SIZE;

    if (offset + sizeof(DataPacket.BlockRead.Data) > sizeof(memoryCard)) {
      return false;
    }

    DataPacket.BlockRead.Address = address;
    memcpy(DataPacket.BlockRead.Data, memoryCard + offset, sizeof(DataPacket.BlockRead.Data));
    pendingReadBlockAddress = address;
    reply->frame = (uint8_t *)&DataPacket;
    reply->length = sizeof(DataPacket);
    return true;

  case CMD_BLOCK_WRITE:
    if (request->dataLength < 8u) {
      return false;
    }

    if (function != FUNC_MEMORY_CARD) {
      return false;
    }

    return executeBlockWrite(
        mapleFrameReadLe32(data + 4u), data + 8u, (uint)(request->dataLength / 4u - 2u), reply);

  case CMD_BLOCK_COMPLETE:
    if (request->dataLength < 8u) {
      return false;
    }

    return executeBlockComplete(mapleFrameReadLe32(data + 4u), function, reply);

  case CMD_GET_CONDITION:
  case CMD_SET_CONDITION:
    return false;

  case CMD_RESPOND_DATA_TRANSFER:
  case CMD_RESPOND_COMMAND_ACK:
    return false;

  default:
    return false;
  }
}

void vmuFinishBlockReadTransmit(bool transmitted)
{
  if (pendingReadBlockAddress == ~0u) {
    return;
  }

  if (transmitted) {
    lastReadBlockAddress = pendingReadBlockAddress;
  }

  pendingReadBlockAddress = ~0u;
}

void vmuInitReplies(void)
{
  // the Maple loop assigns the selected slot address before transmission
  MemoryInfoPacket.Header.Command = CMD_RESPOND_DATA_TRANSFER;
  MemoryInfoPacket.Header.Destination = ADDRESS_DREAMCAST;
  MemoryInfoPacket.Header.Origin = 0u;
  MemoryInfoPacket.Header.NumWords = sizeof(MemoryInfoPacket.Info) / 4u;
  MemoryInfoPacket.Info.Func = FUNC_MEMORY_CARD;
  MemoryInfoPacket.Info.Reserved0 = 0u;
  MemoryInfoPacket.Info.TotalBlocks = __builtin_bswap16(CARD_BLOCKS - 1u);
  MemoryInfoPacket.Info.FATBlock = __builtin_bswap16(FAT_BLOCK);
  MemoryInfoPacket.Info.RootBlock = __builtin_bswap16(ROOT_BLOCK);
  MemoryInfoPacket.Info.DirectoryBlock = __builtin_bswap16(DIRECTORY_BLOCK);
  MemoryInfoPacket.Info.FATBlocks = __builtin_bswap16(NUM_FAT_BLOCKS);
  MemoryInfoPacket.Info.Reserved1 = 0u;
  MemoryInfoPacket.Info.DirectoryBlocks = __builtin_bswap16(NUM_DIRECTORY_BLOCKS);
  MemoryInfoPacket.Info.SaveBlocks = __builtin_bswap16(NUM_SAVE_BLOCKS);
  MemoryInfoPacket.Info.SaveAreaBlock = __builtin_bswap16(VMU_SAVE_AREA_BLOCK);
  MemoryInfoPacket.Info.ExecutionFile = __builtin_bswap32(VMU_EXECUTION_FILE_FIELD);

  DataPacket.Header.Command = CMD_RESPOND_DATA_TRANSFER;
  DataPacket.Header.Destination = ADDRESS_DREAMCAST;
  DataPacket.Header.Origin = 0u;
  DataPacket.Header.NumWords = sizeof(DataPacket.BlockRead) / 4u;
  DataPacket.BlockRead.Func = FUNC_MEMORY_CARD;
  DataPacket.BlockRead.Address = 0u;
}

void vmuFlushOneDirtySector(void)
{
  const uint dirty = __atomic_load_n(&sectorDirty, __ATOMIC_RELAXED);

  if (!dirty || __atomic_load_n(&messagesSinceWrite, __ATOMIC_RELAXED) < FLASH_WRITE_DELAY) {
    return;
  }

  const uint sector = 31u - (uint)__builtin_clz(dirty);
  const uint sectorMask = 1u << sector;
  const uint sectorOffset = sector * FLASH_SECTOR_SIZE;

  // copy only a stable sector while core 1 may still be accepting writes
  const uint32_t generationBefore = __atomic_load_n(&sectorGeneration[sector], __ATOMIC_ACQUIRE);

  if (generationBefore & 1u) {
    return;
  }

  memcpy(flashSectorSnapshot, &memoryCard[sectorOffset], FLASH_SECTOR_SIZE);
  __atomic_thread_fence(__ATOMIC_ACQUIRE);
  const uint32_t generationAfter = __atomic_load_n(&sectorGeneration[sector], __ATOMIC_RELAXED);

  if (generationBefore != generationAfter || (generationAfter & 1u)) {
    return;
  }

  // program the snapshot, then clear dirty only if no newer write arrived
  const uint interrupts = save_and_disable_interrupts();
  flash_range_erase((FLASH_OFFSET * flashData.vmu.currentPage) + sectorOffset, FLASH_SECTOR_SIZE);
  flash_range_program((FLASH_OFFSET * flashData.vmu.currentPage) + sectorOffset,
                      flashSectorSnapshot,
                      FLASH_SECTOR_SIZE);
  restore_interrupts(interrupts);

  if (__atomic_load_n(&sectorGeneration[sector], __ATOMIC_RELAXED) == generationAfter) {
    const uint32_t interruptState = spin_lock_blocking(sharedStateLock);

    if (__atomic_load_n(&sectorGeneration[sector], __ATOMIC_RELAXED) == generationAfter) {
      sectorDirty &= ~sectorMask;
    }

    spin_unlock(sharedStateLock, interruptState);
  }
}

void vmuLoadAndCheckPage(void)
{
  memset(memoryCard, 0, sizeof(memoryCard));
  memcpy(memoryCard, (uint8_t *)XIP_BASE + (FLASH_OFFSET * flashData.vmu.currentPage),
         sizeof(memoryCard)); // read into variable
  __atomic_store_n(&sectorDirty, vmuImageFormatIfBlank(memoryCard, flashData.vmu.currentPage), __ATOMIC_RELAXED);
}

void vmuPageButtonIrq(void)
{
  if (gpio_get_irq_event_mask(BOARD_PAGE_BUTTON) & GPIO_IRQ_EDGE_FALL) {
    gpio_acknowledge_irq(BOARD_PAGE_BUTTON, GPIO_IRQ_EDGE_FALL);
    vmuRequestPageChange(1);
  }
}

void vmuRequestPageChange(int8_t direction)
{
  if (flashData.sys.slot1PeriphType != PERIPHERAL_VMU && flashData.sys.slot2PeriphType != PERIPHERAL_VMU) {
    return;
  }

  const uint32_t pressTime = to_ms_since_boot(get_absolute_time());

  if (direction && vmuCanChangePage() && (pressTime - lastPress) >= 500u) {
    __atomic_store_n(&pageChangeRequest, direction, __ATOMIC_RELAXED);
    lastPress = pressTime;
  }
}

void vmuApplyPendingPageChange(void)
{
  const int8_t pageChange = __atomic_load_n(&pageChangeRequest, __ATOMIC_RELAXED);

  if (pageChange != 0 && !__atomic_load_n(&pageActivationPending, __ATOMIC_RELAXED) && !__atomic_load_n(&sectorDirty, __ATOMIC_RELAXED)) {
    __atomic_store_n(&pageChangeRequest, 0, __ATOMIC_RELAXED);

    if (pageChange > 0) {
      flashData.vmu.currentPage =
          flashData.vmu.currentPage == 8 ? 1 : flashData.vmu.currentPage + 1;
    } else {
      flashData.vmu.currentPage =
          flashData.vmu.currentPage == 1 ? 8 : flashData.vmu.currentPage - 1;
    }

    __atomic_store_n(&pageActivationPending, true, __ATOMIC_RELAXED);
    settingsMarkDirty();
  }
}

void vmuActivatePageAfterFlush(void)
{
  const bool flushed = !__atomic_load_n(&sectorDirty, __ATOMIC_RELAXED) && __atomic_load_n(&messagesSinceWrite, __ATOMIC_RELAXED) >= FLASH_WRITE_DELAY;

  if (flushed && __atomic_load_n(&pageActivationPending, __ATOMIC_RELAXED)) {
    vmuLoadAndCheckPage();
    __atomic_store_n(&pageActivationPending, false, __ATOMIC_RELAXED);

    // the count must be reset before core 1 can see the flag
    detachPollCount = 0u;
    __atomic_store_n(&detachPollsActive, true, __ATOMIC_RELEASE);
  }
}

bool vmuHasDirtySectors(void)
{
  return __atomic_load_n(&sectorDirty, __ATOMIC_RELAXED) != 0u;
}

static bool vmuCanChangePage(void)
{
  return !__atomic_load_n(&pageActivationPending, __ATOMIC_RELAXED) && !__atomic_load_n(&sectorDirty, __ATOMIC_RELAXED);
}

void vmuAllowImmediateFlush(void)
{
  // Maple polling is paused, so no further controller polls can satisfy
  // the usual writeback delay while entering the menu
  __atomic_store_n(&messagesSinceWrite, FLASH_WRITE_DELAY, __ATOMIC_RELAXED);
}

bool vmuAdvanceHotswapPoll(void)
{
  if (!__atomic_load_n(&detachPollsActive, __ATOMIC_ACQUIRE)) {
    return false;
  }

  if (detachPollCount < 5u) {
    detachPollCount++;
  } else {
    detachPollCount = 0u;
    __atomic_store_n(&detachPollsActive, false, __ATOMIC_RELAXED);
  }

  return true;
}

void vmuNoteControllerPoll(void)
{
  // only core 1 writes this while Maple runs, so a plain increment is safe
  const uint32_t messages = __atomic_load_n(&messagesSinceWrite, __ATOMIC_RELAXED);

  if (messages < FLASH_WRITE_DELAY) {
    __atomic_store_n(&messagesSinceWrite, messages + 1u, __ATOMIC_RELAXED);
  }
}

bool vmuMigrateBeforeSplash(void)
{
  MigrationJournal journal;
  bool interrupted = readMigrationJournal(&journal);
  bool retryOriginalPage = false;
  bool resetSettings = interrupted;
  bool foundNativeVMU = false;
  bool needsMigration = interrupted;

  if (interrupted && journal.sourceFormat == VMU_IMAGE_LEGACY) {
    const uint8_t *backup = (const uint8_t *)XIP_BASE + MIGRATION_BACKUP_OFFSET;

    if (migrationCrc(backup, CARD_SIZE) != journal.sourceCrc) {
      // an interrupted journal write may have programmed its header but not
      // its CRC. No page writes begin until the whole journal verifies
      const uint8_t *target = (const uint8_t *)XIP_BASE + FLASH_OFFSET * journal.page;
      const VMUImageFormat targetFormat = vmuImageClassify(target);

      if (targetFormat != VMU_IMAGE_LEGACY || memcmp(target, backup, CARD_SIZE) != 0) {
        panic("VMU migration backup checksum failed");
      }

      retryOriginalPage = true;
      clearMigrationJournal();
      interrupted = false;
    }
  }

  if (!interrupted && !retryOriginalPage && flashHasNoMaplepadData()) {
    eraseLeftoverPages();
  }

  // validate all pages before changing any of them. The journal's page may
  // be half-written, but its complete original image is in the backup slot
  for (uint32_t page = 1u; page <= 8u; ++page) {
    if (interrupted && page == journal.page) {
      continue;
    }

    const uint8_t *source = (const uint8_t *)XIP_BASE + FLASH_OFFSET * page;
    const VMUImageFormat format = vmuImageClassify(source);

    if (format == VMU_IMAGE_INVALID) {
      panic("Unrecognized VMU image; VMUs left untouched");
    }

    if (format == VMU_IMAGE_LEGACY) {
      resetSettings = true;
    }

    if (format == VMU_IMAGE_WIRE_NATIVE) {
      foundNativeVMU = true;
    } else {
      needsMigration = true;
    }
  }

  if (!foundNativeVMU) {
    resetSettings = true;
  }

  if (!needsMigration && !retryOriginalPage) {
    return false;
  }

  if (interrupted) {
    const VMUImageFormat sourceFormat = (VMUImageFormat)journal.sourceFormat;
    const uint8_t *backup = (const uint8_t *)XIP_BASE + MIGRATION_BACKUP_OFFSET;
    const uint32_t sectorMask = prepareMigratedVmuPage(journal.page, sourceFormat, backup);
    writeMigratedVmuPage(journal.page, sectorMask);
    clearMigrationJournal();
  }

  for (uint32_t page = 1u; page <= 8u; ++page) {
    const uint8_t *source = (const uint8_t *)XIP_BASE + FLASH_OFFSET * page;
    const VMUImageFormat format = vmuImageClassify(source);

    if (format == VMU_IMAGE_WIRE_NATIVE) {
      continue; // already migrated on an interrupted earlier boot
    }

    if (format != VMU_IMAGE_LEGACY && format != VMU_IMAGE_BLANK) {
      panic("Unrecognized VMU image; VMUs left untouched");
    }

    uint32_t sourceCrc = 0u;

    if (format == VMU_IMAGE_LEGACY) {
      memcpy(memoryCard, source, CARD_SIZE);

      for (uint32_t offset = 0; offset < CARD_SIZE; offset += FLASH_SECTOR_SIZE) {
        rewriteFlashSector(MIGRATION_BACKUP_OFFSET + offset, memoryCard + offset);
      }

      const uint8_t *backup = (const uint8_t *)XIP_BASE + MIGRATION_BACKUP_OFFSET;

      if (memcmp(backup, memoryCard, CARD_SIZE) != 0) {
        panic("VMU migration backup verification failed");
      }

      sourceCrc = migrationCrc(backup, CARD_SIZE);
    }

    // the journal is committed only after the original page is safely backed
    // up. It remains valid until the converted page verifies successfully
    writeMigrationJournal(page, format, sourceCrc);
    const uint32_t sectorMask = prepareMigratedVmuPage(page, format, format == VMU_IMAGE_LEGACY ? (const uint8_t *)XIP_BASE + MIGRATION_BACKUP_OFFSET : NULL);
    writeMigratedVmuPage(page, sectorMask);
    clearMigrationJournal();
  }

  clearMigrationBackup();
  return resetSettings;
}

static MapleBlockCompletion classifyBlockCompletion(
    uint32_t address, uint32_t lastReadAddress, uint32_t blockCount)
{
  const uint32_t phase = (address >> 16) & 0xffu;
  const uint32_t block = address & 0xffffu;

  if (block >= blockCount) {
    return MAPLE_BLOCK_COMPLETION_INVALID;
  }

  if (phase == 0u && address == lastReadAddress) {
    return MAPLE_BLOCK_COMPLETION_READ;
  }

  if (phase == 4u) {
    return MAPLE_BLOCK_COMPLETION_WRITE;
  }

  return MAPLE_BLOCK_COMPLETION_INVALID;
}

static void markSectorDirty(uint sector)
{
  const uint32_t interruptState = spin_lock_blocking(sharedStateLock);
  sectorDirty |= 1u << sector;
  spin_unlock(sharedStateLock, interruptState);
}

bool vmuReadMonoIcon(uint8_t page, uint8_t icon[128])
{
  memset(icon, 0, 128);

  if (page < 1 || page > 8) {
    return false;
  }

  const uint8_t *image = (const uint8_t *)(XIP_BASE + FLASH_OFFSET * page);

  // the BIOS shape is a little-endian index at root offset 0x4e before word reversal
  const uint8_t *root = image + ROOT_BLOCK * BLOCK_SIZE;
  uint16_t biosIndex = root[0x4d] | (uint16_t)root[0x4c] << 8;

  if (biosIndex >= 124) {
    biosIndex = 0;
  }

  // directory bytes and file contents are word-reversed in wire-native flash
  for (int directory = DIRECTORY_BLOCK; directory > DIRECTORY_BLOCK - NUM_DIRECTORY_BLOCKS; directory--) {
    for (int entry = 0; entry < BLOCK_SIZE; entry += 32) {
      const uint8_t *record = image + directory * BLOCK_SIZE + entry;

      if (record[3] != 0x33 && record[3] != 0xcc) {
        continue;
      }

      int letter;

      for (letter = 0; letter < 12; letter++) {
        if (record[(4 + letter) ^ 3] != "ICONDATA_VMS"[letter]) {
          break;
        }
      }

      if (letter != 12) {
        continue;
      }

      uint16_t block = record[1] | (uint16_t)record[0] << 8;
      const uint16_t fileBlocks = record[27] | (uint16_t)record[26] << 8;

      if (block >= CARD_BLOCKS || fileBlocks == 0 || fileBlocks > CARD_BLOCKS) {
        goto bios_icon;
      }

      const uint8_t *header = image + block * BLOCK_SIZE;
      const uint32_t monoOffset = (uint32_t)header[0x13] | (uint32_t)header[0x12] << 8 |
                                  (uint32_t)header[0x11] << 16 | (uint32_t)header[0x10] << 24;

      if (monoOffset < 0x18 || monoOffset > (uint32_t)fileBlocks * BLOCK_SIZE - 128) {
        goto bios_icon;
      }

      // follow the FAT rather than assuming ICONDATA_VMS is contiguous or at block 198
      uint32_t offset = monoOffset;

      for (uint32_t skipped = 0; skipped < monoOffset / BLOCK_SIZE; skipped++) {
        const uint8_t *fat = image + FAT_BLOCK * BLOCK_SIZE;
        block = fat[(block * 2) ^ 3] | (uint16_t)fat[(block * 2 + 1) ^ 3] << 8;

        if (block >= CARD_BLOCKS) {
          goto bios_icon;
        }

        offset -= BLOCK_SIZE;
      }

      for (int pixelByte = 0; pixelByte < 128; pixelByte++) {
        if (offset == BLOCK_SIZE) {
          const uint8_t *fat = image + FAT_BLOCK * BLOCK_SIZE;
          block = fat[(block * 2) ^ 3] | (uint16_t)fat[(block * 2 + 1) ^ 3] << 8;

          if (block >= CARD_BLOCKS) {
            goto bios_icon;
          }

          offset = 0;
        }

        icon[pixelByte] = image[block * BLOCK_SIZE + (offset ^ 3)];
        offset++;
      }

      return true;
    }
  }

  // no usable custom mono icon; use the indexed BIOS shape instead
bios_icon:
  memcpy(icon, biosMonoIcons[biosIndex], 128);
  return true;
}

static uint32_t migrationCrc(const uint8_t *data, size_t length)
{
  uint32_t crc = 0xffffffffu;

  for (size_t i = 0; i < length; ++i) {
    crc ^= data[i];

    for (uint bit = 0; bit < 8u; ++bit) {
      crc = (crc >> 1u) ^ (0xedb88320u & (0u - (crc & 1u)));
    }
  }

  return ~crc;
}

static void rewriteFlashSector(uint32_t offset, const uint8_t *data)
{
  const uint interruptState = save_and_disable_interrupts();
  flash_range_erase(offset, FLASH_SECTOR_SIZE);
  flash_range_program(offset, data, FLASH_SECTOR_SIZE);
  restore_interrupts(interruptState);
}

// another program's leftovers can fill the VMU pages on a board that never ran MaplePad, such
// as the MicroPython some boards ship with. Any recognized VMU or MaplePad settings rule that out
static bool flashHasNoMaplepadData(void)
{
  const uint8_t *settings = (const uint8_t *)XIP_BASE + SETTINGS_FLASH_OFFSET;
  const bool settings20 = settings[0] == VER_2_0 && settings[1] == 0u;
  const bool settings15 = settings[33] == 0x0au && settings[14] == 0u; // 1.5 version and first-boot bytes

  if (settings20 || settings15) {
    return false;
  }

  for (uint32_t page = 1u; page <= 8u; ++page) {
    const VMUImageFormat format = vmuImageClassify((const uint8_t *)XIP_BASE + FLASH_OFFSET * page);

    if (format == VMU_IMAGE_LEGACY || format == VMU_IMAGE_WIRE_NATIVE) {
      return false;
    }
  }

  return true;
}

// erase every leftover page before formatting any, so losing power partway just repeats this
static void eraseLeftoverPages(void)
{
  for (uint32_t page = 1u; page <= 8u; ++page) {
    if (vmuImageClassify((const uint8_t *)XIP_BASE + FLASH_OFFSET * page) != VMU_IMAGE_BLANK) {
      const uint interruptState = save_and_disable_interrupts();
      flash_range_erase(FLASH_OFFSET * page, CARD_SIZE);
      restore_interrupts(interruptState);
    }
  }
}

static void clearMigrationJournal(void)
{
  const uint interruptState = save_and_disable_interrupts();
  flash_range_erase(MIGRATION_JOURNAL_OFFSET, FLASH_SECTOR_SIZE);
  restore_interrupts(interruptState);
  const uint8_t *erased = (const uint8_t *)XIP_BASE + MIGRATION_JOURNAL_OFFSET;

  for (uint32_t offset = 0; offset < FLASH_SECTOR_SIZE; ++offset) {
    if (erased[offset] != 0xffu) {
      panic("VMU migration journal erase failed");
    }
  }
}

static void clearMigrationBackup(void)
{
  const uint8_t *backup = (const uint8_t *)XIP_BASE + MIGRATION_BACKUP_OFFSET;

  for (uint32_t offset = 0; offset < CARD_SIZE; offset += FLASH_SECTOR_SIZE) {
    bool erased = true;

    for (uint32_t byte = 0; byte < FLASH_SECTOR_SIZE; ++byte) {
      if (backup[offset + byte] != 0xffu) {
        erased = false;
        break;
      }
    }

    if (!erased) {
      const uint interruptState = save_and_disable_interrupts();
      flash_range_erase(MIGRATION_BACKUP_OFFSET + offset, FLASH_SECTOR_SIZE);
      restore_interrupts(interruptState);

      for (uint32_t byte = 0; byte < FLASH_SECTOR_SIZE; ++byte) {
        if (backup[offset + byte] != 0xffu) {
          panic("VMU migration backup erase failed");
        }
      }
    }
  }
}

static bool readMigrationJournal(MigrationJournal *journal)
{
  memcpy(journal, (const uint8_t *)XIP_BASE + MIGRATION_JOURNAL_OFFSET, sizeof(*journal));
  return journal->magic == MIGRATION_JOURNAL_MAGIC &&
         journal->magicInverse == ~MIGRATION_JOURNAL_MAGIC && journal->page >= 1u &&
         journal->page <= 8u &&
         (journal->sourceFormat == VMU_IMAGE_LEGACY || journal->sourceFormat == VMU_IMAGE_BLANK);
}

static void writeMigrationJournal(uint32_t page, VMUImageFormat sourceFormat, uint32_t sourceCrc)
{
  const MigrationJournal journal = {
      MIGRATION_JOURNAL_MAGIC, ~MIGRATION_JOURNAL_MAGIC, page, sourceFormat, sourceCrc};
  memset(flashSectorSnapshot, 0xff, sizeof(flashSectorSnapshot));
  memcpy(flashSectorSnapshot, &journal, sizeof(journal));
  const uint interruptState = save_and_disable_interrupts();
  flash_range_erase(MIGRATION_JOURNAL_OFFSET, FLASH_SECTOR_SIZE);
  flash_range_program(MIGRATION_JOURNAL_OFFSET, flashSectorSnapshot, FLASH_PAGE_SIZE);
  restore_interrupts(interruptState);
  MigrationJournal written;

  if (!readMigrationJournal(&written) || written.page != page || written.sourceFormat != (uint32_t)sourceFormat || written.sourceCrc != sourceCrc) {
    panic("VMU migration journal write failed");
  }
}

static void writeMigratedVmuPage(uint32_t page, uint32_t sectorMask)
{
  const uint32_t pageOffset = FLASH_OFFSET * page;
  const uint8_t *written = (const uint8_t *)XIP_BASE + pageOffset;

  // blank-page recovery may already have written some selected sectors
  // all unselected sectors must still be erased before a sparse write
  for (uint32_t sector = 0; sector < CARD_SIZE / FLASH_SECTOR_SIZE; ++sector) {
    const uint32_t offset = sector * FLASH_SECTOR_SIZE;

    if (!(sectorMask & (1u << sector)) && memcmp(written + offset, memoryCard + offset, FLASH_SECTOR_SIZE) != 0) {
      panic("Blank VMU has unexpected data outside formatted sectors");
    }
  }

  for (uint32_t sector = 0; sector < CARD_SIZE / FLASH_SECTOR_SIZE; ++sector) {
    if (sectorMask & (1u << sector)) {
      const uint32_t offset = sector * FLASH_SECTOR_SIZE;
      rewriteFlashSector(pageOffset + offset, memoryCard + offset);
    }
  }

  if (memcmp(written, memoryCard, CARD_SIZE) != 0 || vmuImageClassify(written) != VMU_IMAGE_WIRE_NATIVE) {
    panic("VMU migration page verification failed");
  }
}

static uint32_t prepareMigratedVmuPage(
    uint32_t page, VMUImageFormat sourceFormat, const uint8_t *source)
{
  uint32_t sectorMask = UINT32_MAX;

  if (sourceFormat == VMU_IMAGE_LEGACY) {
    if (vmuImageClassify(source) != VMU_IMAGE_LEGACY) {
      panic("VMU migration backup is not a 1.5 image");
    }

    vmuImageMigrateLegacy(memoryCard, source, page);
  } else {
    memset(memoryCard, 0xff, CARD_SIZE);
    sectorMask = vmuImageFormatIfBlank(memoryCard, page);

    if (sectorMask == 0u) {
      panic("Blank VMU formatter produced no dirty sectors");
    }
  }

  if (vmuImageClassify(memoryCard) != VMU_IMAGE_WIRE_NATIVE) {
    panic("VMU migration produced an invalid image");
  }

  return sectorMask;
}

static bool executeBlockWrite(uint address, const uint8_t *data, uint numWords, MapleReply *reply)
{
  uint phase = (address >> 16) & 0xFF;
  uint block = address & 0xFFFF;

  if (numWords * sizeof(uint) != PHASE_SIZE) {
    return false;
  }

  uint memoryOffset = block * BLOCK_SIZE + phase * PHASE_SIZE;

  if (memoryOffset + PHASE_SIZE > sizeof(memoryCard)) {
    return false;
  }

  // odd generation while the sector changes, so core 0 never flashes a half-written copy
  const uint sector = memoryOffset / FLASH_SECTOR_SIZE;
  const uint32_t generation = __atomic_load_n(&sectorGeneration[sector], __ATOMIC_RELAXED);
  __atomic_store_n(&sectorGeneration[sector], generation + 1u, __ATOMIC_RELAXED);
  __atomic_thread_fence(__ATOMIC_RELEASE);
  memcpy(&memoryCard[memoryOffset], data, PHASE_SIZE);
  __atomic_store_n(&sectorGeneration[sector], generation + 2u, __ATOMIC_RELEASE);

  markSectorDirty(sector);
  __atomic_store_n(&messagesSinceWrite, 0u, __ATOMIC_RELAXED);

  mapleReplyAck(reply, 0u);
  return true;
}

static bool executeBlockComplete(uint address, uint func, MapleReply *reply)
{
  if (func != FUNC_MEMORY_CARD && func != FUNC_LCD && func != FUNC_VIBRATION) {
    return false;
  }

  const MapleBlockCompletion completion = classifyBlockCompletion(address,
                                                                  func == FUNC_MEMORY_CARD ? lastReadBlockAddress : ~0u,
                                                                  sizeof(memoryCard) / BLOCK_SIZE);

  if (completion == MAPLE_BLOCK_COMPLETION_INVALID) {
    return false;
  }

  if (func == FUNC_MEMORY_CARD) {
    lastReadBlockAddress = ~0u;
  }

  if (completion == MAPLE_BLOCK_COMPLETION_WRITE && func == FUNC_MEMORY_CARD) {
    const uint block = address & 0xffffu;
    const uint memoryOffset = block * BLOCK_SIZE;
    markSectorDirty(memoryOffset / FLASH_SECTOR_SIZE);
    __atomic_store_n(&messagesSinceWrite, 0u, __ATOMIC_RELAXED);
  }

  mapleReplyAck(reply, 0u);
  return true;
}
