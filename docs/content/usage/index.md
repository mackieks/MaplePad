# Usage

This section contains detailed MaplePad usage guidelines and FAQs that aren't answered well elsewhere.

## VMUs

MaplePad contains eight (8) 241-block VMUs, for 1928 blocks of total space. In my testing, there are **no game compatibility issues** when exposing all 241 blocks to the Dreamcast.

Each VMU comes preformatted with a color icon that uses 2 blocks, which is why the BIOS says "239 Free". If you reformat a VMU with a monochrome icon, all 241 blocks will be free.

You can manage the VMUs in the Dreamcast BIOS and Dream Explorer, just like real ones. This includes formatting, selecting icons, and copying files between real VMUs and MaplePad.

***

*How do I switch between virtual VMUs?*

Switch between the virtual VMUs using the page button or button combo you set up [in the menu](/menu/other-settings#page-swap).

The monochrome OLED has an optional VMU page number indicator, since it lacks the unique per-VMU color palettes the color OLED offers.

***

*How do I copy saves between the virtual VMUs on MaplePad?*

Right now, MaplePad can only "mount" a single VMU at a time. 

On RP2040, this is due to memory limitations. RP2350 has enough free memory to mount a second VMU, but I haven't come up with a solid UX approach for switching between the two VMU screens, or changing pages on two VMUs simultaneously. 

So for now, please use the [MaplePad VMU Manager](/manager/) to copy saves between MaplePad's virtual VMUs.

*** 
*Why doesn't MaplePad have a microSD card for infinite VMUs?*

It doesn't align with the project's goals. 
- RP2040 and RP2350A don't have enough pins for a microSD without sacrificing other features, and I do not want RP2040/RP2350A to be "second-class" MaplePad platforms
- The Pico already has built-in flash that we can access over USB, so microSD only offers more space
- Managing more than 8 VMUs manually is onerous, so "infinite" space is only useful when leveraging Game ID *(see next question)*

***

*Why doesn't MaplePad use Game ID to auto-switch between per-game VMUs?*

It's a personal choice on my part:
- Per-game VMUs are empty & soulless; VMUs full of icons spark joy
- 8 VMUs with unique color schemes replicate the original console experience
- Game ID is useless when a user wants to have multiple saves for a single game

## More to come

