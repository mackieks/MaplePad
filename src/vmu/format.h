#pragma once

#include <stdint.h>

#ifdef __cplusplus
extern "C"
{
#endif

#define CARD_BLOCKS 256
#define ROOT_BLOCK 255
#define FAT_BLOCK 254
#define NUM_FAT_BLOCKS 1
#define DIRECTORY_BLOCK 253
#define NUM_DIRECTORY_BLOCKS 13
#define VMU_SAVE_AREA_BLOCK 241
#define NUM_SAVE_BLOCKS 31
#define VMU_EXECUTION_FILE_FIELD 0x00800000u
#define VMU_ICON_FIRST_BLOCK 198

#define BLOCK_SIZE 512
#define CARD_SIZE (CARD_BLOCKS * BLOCK_SIZE)
#define VMU_FLASH_SECTOR_SIZE 4096u

typedef enum {
  VMU_IMAGE_INVALID,
  VMU_IMAGE_BLANK,
  VMU_IMAGE_LEGACY,
  VMU_IMAGE_WIRE_NATIVE
} VMUImageFormat;

uint32_t vmuImageFormatIfBlank(uint8_t *memoryCard, uint32_t currentPage);
VMUImageFormat vmuImageClassify(const uint8_t *memoryCard);
void vmuImageConvertLegacy(uint8_t *memoryCard);
void vmuImageMigrateLegacy(uint8_t *destination, const uint8_t *source, uint32_t page);

#ifdef __cplusplus
}
#endif
