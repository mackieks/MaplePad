# Boards

MaplePad works on any RP2xxx board with at least 2MB of flash.

How many GPIOs MaplePad needs depends on which controller personality and peripherals you choose. The minimum is around 14 for a barebones arcade stick, and the maximum is 30 for RP2040/2350A (38 for RP2350B). 

RP2040 and RP2350A only have 4 ADC channels, so they cannot support simultaneous dual analog sticks and analog triggers. Only RP2350B supports dual analog sticks.

Please check which pins your RP2xxx board breaks out before you buy it!  

## Recommended Boards

### RP2040

Generic purple and black Picos break out all 30 GPIOs with a USB-C port. They are the best choice for RP2040-based MaplePad builds.

Solder Party's RP2040 Stamp is another good option if space is tight, but you'll need to solder up a USB port or SWD probe to flash it.

> [!CAUTION]
> The official Raspberry Pi Pico does not break out all 4 ADC channels, and is missing pins 23, 24 and 25, meaning you can't wire up a mono OLED, RTC, or D button without editing the code. Not recommended!

<div class="image-row">
<img src="/images/board pics/rp2040-purple.jpg">
<img src="/images/board pics/rp2040-black.jpg">
<img src="/images/board pics/rp2040-stamp.jpg">
</div>

### RP2350A

There aren't any Pico form factor RP2350A boards that break out all 30 GPIOs. As a result, the RP2350A Stamp is the only board I can explicitly recommend. You are better off using an RP2350B board.

> [!CAUTION]
> WeAct's RP2350A board doesn't break out pins 23, 24 or 25, meaning you can't wire up a mono OLED, RTC, or D button without editing the code. Not recommended unless you are OK with these tradeoffs!

<div class="image-row">
<img src="/images/board pics/rp2350a-stamp.jpg">
<img src="/images/board pics/rp2350a-black.jpg">
</div>

### RP2350B

> [!NOTE] 
> Dual analog stick functionality requires 6 ADC channels and is only available on RP2350B!

WeAct's RP2350B core board is the best MaplePad platform. Its 2.54mm pitch dual-row headers are easy to solder to and it breaks out every GPIO, including all 8 ADC channels. 

If you need something smaller, SpotPear's RP2350B Linux board also breaks out all GPIOs on half-pitch 1.27mm castellations. It's more challenging to solder to, but the density is unbeatable.

<div class="image-row">
<img src="/images/board pics/rp2350b-square.jpg">
<img src="/images/board pics/rp2350b-small.jpg">
</div>

> [!CAUTION]
> Do not use these boards with PSRAM populated! It conflicts with the Maple Bus. If you accidentally buy a PSRAM version, desolder the PSRAM before flashing MaplePad.
