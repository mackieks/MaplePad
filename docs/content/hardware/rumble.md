# Rumble

MaplePad supports both weighted brushed DC motors for rumble. In industry, these are called **ERM (Eccentric Rotating Mass) actuators**. 

PWM is used with an external drive FET to achieve the full range of rumble intensity the Maple specification requires.

- Xbox / Xbox 360 / Playstation Dualshock rumble motors
- Wiimote, Wii U GamePad rumble motors
- Off-the-shelf coin ERMs, such as those from Vybronics and Jie Yi Electronics

<img src="/images/erms.jpg" style="border-width:0" width="700">

> [!WARNING]
> Linear Resonant Actuators (LRAs) such as Nintendo Switch and Dualsense rumble motors, are not supported.

> [!CAUTION]
> MaplePad's PWM output **CANNOT** drive a rumble motor directly. If you connect the motor directly, you may damage the Pico. Always use the drive circuit shown below.

## Drive Circuit

<img src="/images/rumble.png" style="border-width:0" width="700">

Use an N-channel MOSFET with V<sub>GS(th)</sub> < 3V, and I<sub>DS</sub> ≥ 1A. The FET's source connects to GND, and the gate connects to MaplePad's rumble output pin. Add a ~100kΩ resistor between the source and gate. Connect the ERM between the controller cable +5V rail and the FET's drain.

*Optional:* add a 10V+ 47uF+ electrolytic capacitor in parallel with the motor. This helps avoid voltage sag on the controller's +5V rail in games that drive the motor hard.

*Optional:* add a 1A-rated Schottky diode antiparallel to the motor. This provides a discharge path for the motor's back-EMF when the FET turns off, protecting the FET from frying. This is more important for physically larger motors.

## Suggested Parts (Hand-Solderable)

| Part | Type | Package
|---|---|---|
| VN3205N3-G | N-channel MOSFET | TO-92 (through-hole) 
| AO4404B | N-channel MOSFET | SO-8 (SMD)
| AO3400A | N-channel MOSFET | SOT-23 (SMD)
| B5819W | Schottky diode | SOD-123 (SMD)
| SD103A | Schottky diode | DO-35 (through-hole, small motors only)
| 1N5819 | Schottky diode | DO-41 (through-hole)

## Pin Table

<RumbleTable />

## Pinouts

<Pinouts board="pico1" title="Purple/Black USB-C Pico" rumble />

<Pinouts board="weact-rp2350b-dual-row" title="WeAct RP2350B" rumble />

<Pinouts board="rp2350b-compact-castellated" title="SpotPear RP2350B" rumble />
