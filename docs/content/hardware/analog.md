# Sticks and Triggers

The original Dreamcast controller (HKT-7700) has one analog stick and two analog triggers (4 axes total). 

MaplePad supports up to two analog sticks and two analog triggers (6 axes total).

MaplePad works with the vast majority of analog sticks, sliders, and sensors used in game controllers. The only requirements are **continuous analog output**, **independent axes**, and **3.3V operation**. 

Some Hall effect sticks run from 1.8V; avoid these.

> [!NOTE] 
> Analog sticks that use a digital interface, such as the Retroid Pocket Flip joysticks, are not compatible with MaplePad. These are quite rare.

### Some Supported Joysticks
- Potentiometer joysticks
    - PlayStation, Xbox, GameCube/Wii/Wii U, Steam Deck sticks
    - PSP and PS Vita sticks
    - 3DS sliders
    - Nintendo Switch and Switch 2 sticks
    - Any Alps thumbstick (RKJXV, RKJX2, etc.)
- Hall effect joysticks
    - Nintendo Switch, Steam Deck, ROG Ally Hall sticks
    - K-Silver, GuliKit, YTL, etc.
- TMR joysticks
    - K-Silver, YTL, Ginful, etc.

<img src="/images/stix.jpg" style="border-width:0" width="700">

> [!TIP] 
> Because MaplePad can invert each analog stick axis, and also swap the two axes, potentiometer analog stick wiring is quite flexible. If an axis is backwards, simply invert it in the MaplePad menu instead of flipping the 3.3V and GND wires.

> [!CAUTION] 
> Active joysticks (Hall, TMR) must be powered correctly according to their specifications; they can be damaged if you swap 3.3V and GND! You can still invert/swap their axes in the menu if needed.

### Some Supported Triggers
- Potentiometer triggers, i.e. Xbox, GameCube, Wii Classic Controller
- Carbon film triggers, i.e. Dualshock
- Carbon pill tactile switches, i.e. SKEYAJA010
- Various off-the-shelf linear pot sliders
- Hall effect sensors
- TMR sensors
- Force-sensing resistors and load cells (lol!)

> [!TIP] 
> Like the analog sticks, if a trigger output is "backwards", you can simply invert it in the MaplePad menu instead of flipping the 3.3V and GND wires. (Polarized active sensors like Hall and TMR must still be powered correctly according to their datasheets.)

## Pin Table

<AnalogTable />

> [!NOTE] 
> Dual analog stick mode requires 6 ADC channels, and is only available on RP2350B!

## Pinouts

<Pinouts board="pico1" title="Purple/Black USB-C Pico" analog />

<Pinouts board="weact-rp2350b-dual-row" title="WeAct RP2350B" analog />

<Pinouts board="rp2350b-compact-castellated" title="SpotPear RP2350B" analog />
