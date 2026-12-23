# Wiring

MaplePad v2.0's pinout is different from previous versions. MaplePad 1.5 wiring will no longer function once you flash MaplePad v2.0 firmware.

> [!NOTE] 
> If you're upgrading a MaplePad v1.5 controller to MaplePad v2.0, you should rewire it *before* you flash the new firmware! See [Upgrading from v1.5](/flashing/upgrade) for more details.

Sorry, I understand this is inconvenient for users! But MaplePad v2.0 is such a complete ground-up rewrite that I couldn't justify keeping the old, poorly planned pinout. 

The new pinout allows for much cleaner wiring inside custom controllers and fightsticks.

## Controller Cable

<CableTable />

<img src="/images/plug.png" style="border-width:0" width="700">

## Motherboard

TODO

## Pin Table

<PinTable />

## RP2040

> [!WARNING] 
> This is **not** an official Raspberry Pi Pico pinout. The official Pico is not recommended for MaplePad. See [Boards](/hardware/boards) for details.

<Pinouts board="pico1" title="Purple/Black USB-C Pico" />

## RP2350B

<Pinouts board="weact-rp2350b-dual-row" title="WeAct RP2350B" panther />

<Pinouts board="rp2350b-compact-castellated" title="SpotPear RP2350B" panther />
