# Microphone

You must connect a supported I²S microphone to MaplePad for Dreamcast Microphone emulation to function.

Two I²S microphones are supported:
- TDK InvenSense INMP441 ([datasheet](https://www.mouser.com/datasheet/2/400/INMP441-1112508.pdf))
- TDK InvenSense ICS-43434 ([datasheet](https://product.tdk.com/system/files/dam/doc/product/sw_piezo/mic/mems-mic/data_sheet/ds-000069-ics-43434-v1.2.pdf))

> [!NOTE]
> These mics were chosen because they are widely available in module form, and also because they natively support the Dreamcast's 8.0854 kHz and 11.02557 kHz sample rates, meaning MaplePad doesn't need to perform audio resampling on the latency-sensitive mic hot path.

Both the INMP441 and ICS-43434 are *bottom-ported*. Orient the bottom side of the PCB, which has a small hole, toward yourself or the user, for best audio quality.

You can test your microphone with [240p Test Suite by Artemio](https://artemiourbina.itch.io/240p-test-suite).

## Mic Modules

Both the INMP441 and ICS-43434 are available in easy-to-solder modules. 

However, there is a ***BIG*** caveat: the prevalence of counterfeit and falsely advertised modules.

These are real INMP441 modules. Note the large mic package size, visible solder joints, and legible `441` marking.
<div class="image-row">
<img src="/images/inmp441.jpg">
<img src="/images/inmp441-2.jpg">
</div>

These are real ICS-43434 modules. Note the clearly visible `434` marking on the microphone package.
<div class="image-row">
<img src="/images/ics43434.jpg">
<img src="/images/43434-real.webp">
</div>

***

These are **FAKE** INMP441 and ICS-43434 modules. Note the smaller mic package, and the `CU21` and `762` markings, neither of which match the real INMP441 or ICS-43434.

<div class="image-row">
<img src="/images/fake-mic.jpg">
<img src="/images/fake-43434.avif">
</div>

> [!CAUTION]
> These falsely-advertised modules use mystery parts. They may not support the Dreamcast's audio sampling rate, and have major functional issues, like a varying signal offset that can cause intermittent silence. **Avoid at all costs!**

Unfortunately, many online sellers use photos of the real INMP441, but send buyers fake modules. In many cases, the sellers may not even understand that they're selling the wrong thing. 

The ICS-43434 is newer, meaning there's more authentic stock floating around, and it's less counterfeited as a result. Opt for an ICS-43434 module whenever possible.

## Pin Table

<MicTable />

> [!NOTE]
> Don't forget to connect L/R (aka SEL) to GND!

## Pinouts

<Pinouts board="pico1" title="Purple/Black USB-C Pico" mic />

<Pinouts board="weact-rp2350b-dual-row" title="WeAct RP2350B" mic />

<Pinouts board="rp2350b-compact-castellated" title="SpotPear RP2350B" mic />
