# Device Identity

**Device Identity** is where you select the controller type you want to emulate, AKA the controller personality.

MaplePad supports five official controller personalities:

- [HKT-7700](#hkt-7700-standard-controller) *(Standard Controller)*
- [HKT-7300](#hkt-7300-arcade-stick) *(Arcade Stick)*
- [HKT-7500](#hkt-7500-twin-stick) *(Twin Stick)*
- [Konami Pop’n Music Controller](#konami-pop-n-music-controller)
- [PantherDC](#pantherdc) *(Dual Analog Sticks)*

Each controller personality and its options are explained in detail below.

<details class="controller-personality" open>

<summary>

## HKT-7700 - Standard Controller

</summary>

<div class="device-identity-layout">

<div class="device-identity-images">

<img src="/images/hkt7700.png" alt="HKT-7700 Standard Controller">
<img src="/images/color-device-identity-hkt-7700-second-stick-acquire-row-0-scroll-0-6af20faa.png" alt="HKT-7700 device identity menu">

</div>

<div class="device-identity-text">

HKT-7700 is the standard Dreamcast controller and MaplePad's default.

- A B X Y buttons
- Start button
- Primary D-pad
- Primary Analog Stick
- Two Analog Triggers

<div class="controller-options">

- **Second Stick**
  - Enabling this acquires and sends Secondary Analog Stick data over Maple Bus. Useful for homebrew.

> [!NOTE]
> This does NOT change the capabilities MaplePad reports in its DeviceInfo Function Definition block.

- **Report S2**
  - Enabling this changes MaplePad's HKT-7700 DeviceInfo Function Definition block to report the Secondary Analog Stick.

> [!WARNING]
> This **WILL** break many retail games that check for a stock HKT-7700 DeviceInfo packet. Only useful for homebrew and some WinCE games / prototypes.

</div>

</div>

</div>

</details>

---

<details class="controller-personality">

<summary>

## HKT-7300 - Arcade Stick

</summary>

<div class="device-identity-layout">

<div class="device-identity-images">

<img src="/images/hkt7300.png" alt="HKT-7300 Arcade Stick">
<img src="/images/color-device-identity-hkt-7300-digital-inputs-row-0-scroll-0-85f5c1bb.png" alt="HKT-7300 device identity menu">
<img src="/images/color-device-identity-hkt-7300-analog-stick-priority-row-4-scroll--1-098f3163.png" alt="HKT-7300 device identity menu">

</div>

<div class="device-identity-text">

HKT-7300 is the official Dreamcast Arcade Stick.

- A B X Y C Z buttons
- Start button
- Primary D-pad

<br>

<div class="controller-options">

- **Use Analog**
  - Enabling this allows the Primary Analog Stick to drive the HKT-7300 D-pad. <br>  <br>
- **Priority**
  - Determines whether the Primary Analog Stick or D-pad take precedence.
  - As an example, imagine the analog stick is being held left and D-pad is being held right.
    - **Stick:** Analog stick takes priority. Output is left.
    - **D-pad:** D-pad takes priority. Output is right.
    - **Combine:** Output is left + right. If SOCD is enabled, this will be filtered according to the SOCD mode.

</div>

</div>

</div>

</details>

---

<details class="controller-personality">

<summary>

## HKT-7500 - Twin Stick

</summary>

<div class="device-identity-layout">

<div class="device-identity-images">

<img src="/images/hkt7500.png" alt="HKT-7300 Arcade Stick">
<img src="/images/color-device-identity-hkt-7500-digital-inputs-row-0-scroll-0-03b19781.png" alt="HKT-7300 device identity menu">
<img src="/images/color-device-identity-hkt-7500-analog-stick-priority-row-8-scroll--1-45cfdac1.png" alt="HKT-7300 device identity menu">

</div>

<div class="device-identity-text">

HKT-7500 is the official Dreamcast Twin Stick, released exclusively in Japan for Cyber Troopers Virtual-On.

- Primary D-pad
- Secondary D-pad
- ABXY buttons (thumb buttons and triggers on the joysticks)
- D button ("Pause")
- Start button

  
<div class="controller-options">

- **Dual Analog**
  - Enabling this allows the Primary and Secondary Analog Sticks to drive the HKT-7500 dual D-pads. Only available on RP2350B. <br>

> [!WARNING]
> Dual Analog is only available on RP2350B.

<br>

- **Priority**
  - Determines whether the Analog Sticks or D-pads take precedence.
  - As an example, imagine the Primary Analog Stick is being held left and Primary D-pad is being held right.
    - **Stick:** Analog stick takes priority. Output is left.
    - **D-pad:** D-pad takes priority. Output is right.
    - **Combine:** Output is left + right. If SOCD is enabled, this will be filtered according to the SOCD mode.

</div>

</div>

</div>

</details>

---

<details class="controller-personality">

<summary>

## Konami Pop’n Music Controller

</summary>

<div class="device-identity-layout">

<div class="device-identity-images">

<img src="https://retromania-shop.com/cdn/shop/files/IMG_3772_6993976a-4473-4724-8695-a5c51614e952.jpg?v=1758548901&width=645" alt="Pop'N Music Konami Controller Sega Dreamcast – Retromania">
<img src="/images/color-device-identity-popn-default-row-0-scroll-0-72ac931a.png">

</div>

<div class="device-identity-text">

The Konami Pop'n Music Controller was designed exclusively for Pop'n Music. While you can technically use it in other games, it's not recommended.

- A B X Y C buttons
- Primary D-pad
- Start button <br>

The button mapping is as follows:

- Left White - D-pad Left
- Left Yellow - D-pad Up
- Left Green - D-pad Down
- Left Blue - D-pad Right
- Red - A
- Right Blue - X
- Right Green - B
- Right Yellow - Y
- Right White - C

</div>

</div>

</details>

---

<details class="controller-personality">

<summary>

## PantherDC

</summary>

<div class="device-identity-layout">

<div class="device-identity-images">

<img src="https://j2games.com/cdn/shop/products/694px-Panther_DC_0426590e-2c68-4bf4-9c13-ae4052750f31.jpg?v=1625105927" alt="Panther DC Trackball Controller (Sega Dreamcast)">
<img src="/images/color-device-identity-panther-default-row-0-scroll-0-51151f05.png">

</div>

<div class="device-identity-text">

The Mad Catz PantherDC is the ultimate Dreamcast controller, using every single input the Maple Bus can enumerate. <br>  <br> Please note that MaplePad doesn't emulate the Panther's trackball, and instead treats the secondary analog stick as a normal two-axis joystick.

- A B X Y C Z D buttons
- Start button
- Primary Analog Stick
- Secondary Analog Stick
- Primary D-pad
- Secondary D-pad
- Two Analog Triggers

> [!NOTE]
> PantherDC is only recognized by a few games, like KISS Psycho Circus, Outtrigger, Quake III Arena, and Unreal Tournament. Mileage may vary.

> [!WARNING]
> This controller personality is only available on RP2350B.

</div>

</div>

</details>
