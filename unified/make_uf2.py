"""Pack the RP2040 and RP2350 firmware into one UF2.

Every UF2 block names the chip family it is for, and each chip's bootrom skips
blocks for the other one. The RP2350 inputs (boot selector plus one image per
package) become a single transfer, because the bootrom reboots as soon as one
numbered set of blocks is complete.
"""

import argparse
from pathlib import Path
import struct

BLOCK_SIZE = 512
PAGE_SIZE = 256
SECTOR_SIZE = 4096
MAGIC_START0, MAGIC_START1, MAGIC_END = 0x0A324655, 0x9E5D5157, 0x0AB16F30
FAMILY_FLAG = 0x2000
RP2040, ABSOLUTE, RP2350_ARM_S = 0xE48BFF56, 0xE48BFF57, 0xE48BFF59

FLASH_BASE = 0x10000000
# VMU pages 1-8, settings, migration journal and backup; the file must never touch them
USER_DATA = range(FLASH_BASE + 0x20000, FLASH_BASE + 0x180000)
FLASH_END = FLASH_BASE + 0x200000  # smallest supported flash


class Block:
    def __init__(self, raw):
        fields = struct.unpack("<8I", raw[:32])
        magic0, magic1, self.flags, self.address, size, self.number, self.count, self.family = fields
        if (magic0, magic1, struct.unpack("<I", raw[-4:])[0]) != (MAGIC_START0, MAGIC_START1, MAGIC_END):
            raise ValueError("not a UF2 block")
        if size != PAGE_SIZE or not self.flags & FAMILY_FLAG or self.address % PAGE_SIZE:
            raise ValueError(f"unsupported UF2 block for 0x{self.address:08x}")
        self.raw = raw

    def numbered(self, number, count):
        return Block(self.raw[:20] + struct.pack("<2I", number, count) + self.raw[28:])


def read_blocks(path):
    data = Path(path).read_bytes()
    if not data or len(data) % BLOCK_SIZE:
        raise ValueError(f"{path}: not a whole number of UF2 blocks")
    return [Block(data[i:i + BLOCK_SIZE]) for i in range(0, len(data), BLOCK_SIZE)]


def renumber(blocks):
    return [block.numbered(i, len(blocks)) for i, block in enumerate(blocks)]


def check_flash(blocks, name):
    addresses = [block.address for block in blocks]
    if not addresses:
        raise ValueError(f"{name}: no firmware blocks")
    if len(set(addresses)) != len(addresses):
        raise ValueError(f"{name}: images overlap in flash")
    for address in addresses:
        # the bootrom erases whole sectors
        sector = address - address % SECTOR_SIZE
        if sector in USER_DATA or not FLASH_BASE <= address < FLASH_END:
            raise ValueError(f"{name}: 0x{address:08x} is outside the firmware area")


def unify(rp2040_blocks, rp2350_images):
    """Return the unified file's blocks in order."""
    rp2040 = [block for block in rp2040_blocks if block.family == RP2040]
    # picotool's workaround block for RP2350-E10; it comes first and is the same in every image
    workaround = [block for block in rp2350_images[0] if block.family == ABSOLUTE]
    rp2350 = [block for image in rp2350_images for block in image if block.family == RP2350_ARM_S]
    check_flash(rp2040, "RP2040")
    check_flash(rp2350, "RP2350")
    rp2040, rp2350 = renumber(rp2040), renumber(rp2350)
    # each chip reboots after its last block, so hold both back to the end: otherwise
    # the drive vanishes mid-copy and Windows reports a write error
    return workaround + rp2040[:-1] + rp2350[:-1] + [rp2040[-1], rp2350[-1]]


def main():
    parser = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    parser.add_argument("--rp2040", required=True, type=Path)
    parser.add_argument("--rp2350", required=True, type=Path, nargs="+", help="boot selector first, then each package's image")
    parser.add_argument("--output", required=True, type=Path)
    args = parser.parse_args()
    try:
        blocks = unify(read_blocks(args.rp2040), [read_blocks(path) for path in args.rp2350])
    except ValueError as error:
        parser.exit(1, f"error: {error}\n")
    args.output.write_bytes(b"".join(block.raw for block in blocks))
    print(f"Wrote {args.output} ({args.output.stat().st_size // 1024} KiB) for RP2040, RP2350A and RP2350B")


if __name__ == "__main__":
    main()
