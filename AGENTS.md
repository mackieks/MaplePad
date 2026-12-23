# Notes for contributors and coding agents

Read and follow [CODE_STYLE.md](CODE_STYLE.md) before changing any code. It's
short, and its
[Cores and shared state](CODE_STYLE.md#cores-and-shared-state) section
prevents real bugs.

## Before committing

1. Format the changed C files: `clang-format -i <files>` (uses `.clang-format`
   and skips everything in `.clang-format-ignore`).
2. Build all three firmware targets, each in its own build directory:

   ```sh
   cmake -S . -B build-rp2040 -G Ninja -DCMAKE_BUILD_TYPE=Release -DPICO_PLATFORM=rp2040 -DPICO_BOARD=pico
   cmake -S . -B build-rp2350a -G Ninja -DCMAKE_BUILD_TYPE=Release -DPICO_PLATFORM=rp2350-arm-s -DPICO_BOARD=pico2
   cmake -S . -B build-rp2350b -G Ninja -DCMAKE_BUILD_TYPE=Release -DPICO_PLATFORM=rp2350-arm-s -DPICO_BOARD=weact_studio_rp2350b_core
   cmake --build build-rp2040 && cmake --build build-rp2350a && cmake --build build-rp2350b
   ```

   The Pico SDK, toolchain and Ninja come from the Raspberry Pi Pico VS Code
   extension (`~/.pico-sdk`). The top of `CMakeLists.txt` picks them up.
   For a release, `cmake -S unified -B build-unified -G Ninja` and
   `cmake --build build-unified` pack all three into one `MaplePad-2.uf2`.
   Copy it to the BOOTSEL drive to test it; `picotool load` writes the RP2040
   half to an RP2350.

Keep Maple wire bytes, PIO timing, the flash layout and core ownership
unchanged unless the task is to change them. Compare changed packets byte for
byte with a capture from real hardware. Say which checks still need a
Dreamcast or logic analyzer, since a passing build isn't hardware validation.

## Licensing

The Maple RX/TX PIO programs in `src/maple/*.pio` are adapted from Colin
Luoma's Pico2Maple. Keep the license notices in those files, and in the
vendored `lib/pickaxes`.
