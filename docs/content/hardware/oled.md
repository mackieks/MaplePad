# OLED

MaplePad supports two OLED variants: 
- Monochrome 0.96" 128x64 SSD1306 I²C OLED
- Color 0.95" 96x64 SSD1331 SPI OLED

<div class="image-row">
<img src="/images/mono-oled.jpg">
<img src="/images/color-oled.jpg">
</div>

> [!NOTE] 
> No other OLED types are supported at this time.

## OLED Selection

**MaplePad v2.0 no longer has an OLED Select pin, like MaplePad v1.5 did.**

The I²C OLED and SPI OLED connect to completely separate pins, and only one of the OLEDs can be active at once.

The firmware checks for the SSD1306 I²C OLED once at power-on, and if it responds, it uses the SSD1306 I²C OLED. If there's no response, it uses the SSD1331 SPI OLED.

**If you wire up both, the SSD1306 I²C OLED will always take priority.**

## Pin Table

<OledTable />

> [!NOTE] 
> Connect `CS` on the SSD1331 SPI OLED directly to GND!

## Pinouts

<Pinouts board="pico1" title="Purple/Black USB-C Pico" oled />

<Pinouts board="weact-rp2350b-dual-row" title="WeAct RP2350B" oled />

<Pinouts board="rp2350b-compact-castellated" title="SpotPear RP2350B" oled />
