# MaplePad🍁<br/>

<img src="images/maplepad_logo_shadow.png" alt="MaplePad menu" align="right" width="300px">

MaplePad is an all-in-one, open source Dreamcast controller and peripheral emulator. Version 2.0 has been rewritten from the ground up with tons of new features and perfect game compatibility. (The old version is archived in the `v1.5` branch.)

MaplePad can emulate five types of Dreamcast controller, with 8 built-in 241-block virtual VMUs, rumble and microphone support, a color OLED VMU screen with dozens of beautiful animated color palettes, and perfect compatibility with all Dreamcast games including Windows CE titles and homebrew.

It runs on both RP2040 and RP2350 and is great for custom Dreamcast controllers and fightsticks, as well as Dreamcast portables.

Full documentation on [**https://maplep.ad**](https://maplep.ad)!

<img src="./images/demo.png" style="border-width:0" width="700">

<img src="images/palette6.gif" alt="Palettes" width="288"> <img src="images/stick-test.gif" alt="Stick test" width="288">

## Features

- **Full FT₀** **(controller) support with selectable device personalities**
  - HKT-7700 *(Standard Controller)*
  - HKT-7300 *(Arcade Stick)*
  - HKT-7500 *(Twin Stick)*
  - Konami Pop'n Music Controller
  - PantherDC *(Dual Analog Sticks)*
- **Full FT₁** **(storage) support for virtual VMUs**
  - 8 virtual 241-block VMUs, for 1928 blocks of total space
  - Swap VMUs on demand with a dedicated button or configurable button combo
- **Full FT₂** **(LCD) support for VMU display**
  - Monochrome 128x64 SSD1306 I²C OLED
  - Full-color 96x64 SSD1331 SPI OLED with customizable animated per-VMU color palettes
- **Full FT₃ (timer/RTC/buzzer) support**
  - Supports RV-3028-C7 I²C real-time clock for timekeeping when unplugged
  - Works with OpenMenu's VMU Time Sync to automatically set the Dreamcast BIOS clock
  - Passive piezo buzzer for hardware-accurate beeps in compatible games
- **Full FT₄ (microphone) support**
  - Supports INMP441 and ICS-43434 low-noise I²S digital microphones
  - Works with Seaman, O.to.i.Re, and voice chat for Alien Front Online, Planet Ring, etc.
- **Full FT₈** **(rumble / Puru Puru) support**
  - Fully accurate Performance TremorPak emulation
  - PWM rumble output to drive ERM and coin rumble motors
- **Flexible Virtual Peripherals**
  - Mount any virtual peripheral in Slot 1 and Slot 2
  - Use two different peripherals simultaneously on any controller type
- **Perfect Compatibility**
  - Brand new Maple Bus PIO engine courtesy of [Colin Luoma](https://github.com/cluoma)
  - VMUs and rumble work in all Dreamcast software; no flickering or dropouts
- **Robust Menu**
  - OLED configuration menu with button tester, calibration, deadzone adjustment, etc.
  - Access the menu at any time in-game via a configurable button combo
- **[MaplePad VMU Manager](https://github.com/mackieks/MaplePad-VMU-Manager/releases) (PC)**
  - Connects over USB to MaplePad VMU Manager on Windows, allowing save file import/export, icon import/export, icon and color editing, Real Mode, etc.
- **Advanced Stuff**
  - Granular stick and trigger shaping & response curves via [Pickaxes](https://github.com/loopj/pickaxes)
  - Expert joystick visualizer
  - Digital mode option for triggers and joysticks
  - Analog joystick modes for HKT-7300 and HKT-7500
  - Various dual-stick reporting modes for maximum homebrew compatibility
  - **Turbo** with adjustable frequency
  - **SOCD** filtering with four different modes
  - Faster response time than OEM controllers

## Non-Features / To-Do
Things MaplePad **can't** do yet

- Fishing Rod emulation
- Mouse & Keyboard emulation
- Maracas emulation
- DreamEye emulation
- VMU connected to Dreamcast *sans* controller (retail software limitation)
- Standalone VMU emulation
- SD card for VMU saves *(never)*

## Usage

Please visit [**https://maplep.ad**](https://maplep.ad) for a complete user guide, including recommended RP2xxx boards, wiring, flashing, and more.

## License

MaplePad is licensed permissively under the [MIT License](https://github.com/mackieks/MaplePad/blob/main/LICENSE).


## Special Thanks

- [Charlie Cole](https://github.com/charcole) • Got me started on this Maple adventure
- [Colton Pawielski](https://github.com/cepawiel) • Wrote rumble testing homebrew
- [Colin Luoma](https://github.com/cluoma) • Graciously shared his Maple PIO engine
- [James Smith (loopj)](https://github.com/loopj) • Creator of the [Pickaxes](https://github.com/loopj/pickaxes) joystick library
- [Wesk](https://x.com/WeskMods) • Longterm playtesting support
