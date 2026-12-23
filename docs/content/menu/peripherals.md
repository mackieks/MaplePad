# Peripherals

MaplePad has two subperipheral slots, just like a real Dreamcast controller. It currently supports three peripherals, which you can assign to slots in this menu:
- VMU
- Rumble Pack (Purupuru Pack)
- Microphone

<div class="menu-screens">
<img src="/images/color-peripherals-hkt-7700-single-stick-row-0-scroll-0-02951db7.png">
<img src="/images/color-peripherals-slot1-vmu-slot2-none-row-0-scroll-0-41a92cd9.png">
<img src="/images/color-peripherals-slot1-vmu-slot2-microphone-row-10-scroll--3-0890378e.png">
</div>

> [!NOTE]
> Both slots remain available regardless of which controller personality (device identity) you've selected. This means you can use two peripherals when emulating an HKT-7300 or HKT-7500, which normally only have one slot!

Currently, both peripherals **must be unique**. In other words, you cannot mount two VMUs, two rumble packs, or two microphones.

## VMU Palette Editor

> [!NOTE]
> VMU color palettes are exclusive to the color 0.95" 96x64 SSD1331 SPI OLED. The Palette Editor menu is hidden when the monochrome OLED is in use.

When a VMU is selected in either peripheral slot, and the color SPI OLED is in use, the Palette Editor option will become available in that slot's menu.

The VMU Palette Editor lets you define per-VMU color schemes that show up in every game. It's very robust and goes far beyond just individual colors!

Use the D-pad, A and B to navigate in the Palette Editor. This menu uses nested selection; look for the white arrows or cursor to tell which item is currently active.

> [!CAUTION] REMINDER
> **Changes in the Palette Editor are only saved when you select Save & Exit from the main menu.** <br>  <br> If you unplug your controller or turn off the Dreamcast before selecting Save & Exit, you will lose all of your changes.

Each VMU starts out set to a static color. There are 24 colors to choose from.

<div class="menu-screens">
<img src="/images/palette1.gif">
</div>

There are also 24 predefined color gradients to choose from.

<div class="menu-screens">
<img src="/images/palette2.gif">
</div>

> [!NOTE] Changing Gradient Direction
> Hold X while in the gradient menu and press directions on the D-pad to change the orientation of the gradient! Diagonals work, too.

Gradients can be animated as well. Select the gradient you want first, then switch to the `animated` option and choose the animation direction.

<div class="menu-screens">
<img src="/images/palette3.gif">
</div>

There are more animations to choose from, too. 

- Plasma, with various color schemes:
    - Gradient = colors pulled from the gradient you selected
    - Cool and Warm halves of the color wheel
    - Monochrome
    - Rainbow
- Rainbow = full-screen color cycle (same as the menu itself)

<div class="menu-screens">
<img src="/images/palette4.gif">
</div>

Finally, there's a realistic LCD option which closely mimics the original VMU screen. You can also invert the image in this mode.

<div class="menu-screens">
<img src="/images/palette5.gif">
</div>

Once you're done setting up your VMU palettes, press B to return to the main menu. 

**Don't forget to select Save & Exit, otherwise your changes will be lost!**

## Beep Options

When a VMU is selected in a given peripheral slot, the Beep Options menu will become selectable for that slot. 

<div class="menu-screens">
<img src="/images/color-beep-options-beep-enabled-1-startup-1-row-0-scroll-0-d8e340c4.png">
<img src="/images/color-beep-options-startup-random-row-2-scroll-0-38e85401.png">
</div>

### Enable Beep
This globally enables or disables the piezo buzzer. 

### Startup Beep
With this option enabled, MaplePad will emit a short beep when it powers on, mimicking the original VMU's "low battery" beep. The pitch is identical to a real VMU.

### Beep Mode
When Startup Beep is enabled, you can choose whether MaplePad beeps on every single power-on (`Always`), or only 10% of the time (`Random`).

## Microphone Settings

<div class="menu-screens">
<img src="/images/color-mic-settings-hkt-7700-single-stick-row-0-scroll-0-0dc88e8a.png">
</div>

This option lets you control the microphone's gain. The default value is suitable for most usecases, but if audio is too quiet, or your microphone is located far away (i.e. in an arcade cabinet) you can increase it to compensate.
