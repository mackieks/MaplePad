# Flash slots used only by the unified UF2 on RP2350. The boot selector takes the
# first sector and starts the image for the fitted package. Both slots sit above
# the settings, VMU pages and migration backup (which end at 0x180000) and inside
# the 2 MiB that every supported board has.
set(MAPLEPAD_SLOT_SIZE 0x40000)
set(MAPLEPAD_RP2350A_SLOT 0x180000)
set(MAPLEPAD_RP2350B_SLOT 0x1C0000)
