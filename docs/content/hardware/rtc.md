# Clock

MaplePad supports an RV-3028-C7 I²C RTC for timekeeping. Connecting an RTC has a few usecases:

- New VMU save files will be timestamped with the correct date and time, instead of a placeholder value
- OpenMenu's "VMU Time Sync" function can pull the date and time from MaplePad, ensuring your Dreamcast is always set to the right time, even if its clock battery is drained

The RV-3028-C7 connects to the same I²C pins as the monochrome SSD1306 I²C OLED, if it's being used, and is automatically detected by the firmware. You still need to [set the date and time] once on startup. 

Pimoroni PIM449 is the recommended module. It's easy to solder to, has a replaceable battery, and will keep time without power for a few years.

<div align="center">
<img src="/images/rv3028.webp" style="border-width:0" width="400">
</div>

> [!WARNING]
> RV-3028-C7 modules that use a supercapacitor will only last a week or two, and are **not supported** without code changes. MaplePad expects a primary (i.e. non-rechargeable) backup battery, and disables the RV-3028-C7's trickle charger. 

***

# Buzzer

To emulate the VMU's speaker, connect a **3.3V passive piezo buzzer** between GND and MaplePad's `BUZZER` pin. The buzzer enables the following behaviors:

- An optional beep at power-on
- Beeps in Dreamcast games such as Dynamite Cop, Skies of Arcadia, and more
- Beeps in OpenMenu on settings save and other homebrew

> [!WARNING]
> Active buzzers are not supported! MaplePad uses PWM to generate different beep frequencies, which only works with **passive buzzers**.

<div align="center">
<img src="/images/piezo.avif" style="border-width:0" width="400">
</div>

***

## Pin Table

<RtcTable />

## Pinouts

<Pinouts board="pico1" title="Purple/Black USB-C Pico" rtc />

<Pinouts board="weact-rp2350b-dual-row" title="WeAct RP2350B" rtc />

<Pinouts board="rp2350b-compact-castellated" title="SpotPear RP2350B" rtc />
