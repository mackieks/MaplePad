# Other Settings

This submenu includes a lot of important miscellaneous settings.

<div class="menu-screens">
<img src="/images/color-settings-slot1-none-slot2-vmu-row-0-scroll-0-ef029302.png">
<img src="/images/color-settings-hkt-7700-single-stick-row-7-scroll--2-9fd2fe0a.png">
</div>

## In-Game Menu

<div class="menu-screens">
<img src="/images/color-in-game-menu-features-off-row-0-scroll-0-ff8e4afd.png">
<img src="/images/color-in-game-menu-hkt-7700-single-stick-row-0-scroll-0-ba3c0c26.png">
<img src="/images/color-in-game-menu-enabled-1-combo-2-row-0-scroll-0-bd4adad7.png">
</div>

In MaplePad v2.0, you can access the menu at any time in-game by holding a button combo. There are three button combo options:
- **X + Y + Start** (default)
- **A + B + X + Y**
- **D-Pad Down + A + X**

The required hold duration is also customizable.

If you don't want to be able to trigger the in-game menu (say, for an arcade cabinet setup), you can disable it with the toggle. 

> [!WARNING] NOTE
> Holding ***Start + Y*** on power-up to enter the menu always works, even if the In-Game Menu is disabled. This startup button combo is hardcoded and cannot be disabled.

## Page Swap

<div class="menu-screens">
<img src="/images/color-page-swap-slot1-none-slot2-vmu-row-0-scroll-0-1cc5ee52.png">
<img src="/images/color-page-swap-button-0-combo-3-row-4-scroll-0-429102ef.png">
</div>

If you wired up [the dedicated VMU page button](/hardware/page), the toggle in this submenu lets you enable or disable it. 

The in-game VMU Page Button Combo can be enabled/disabled and customized here, too. There are four options:
- **Start + D-Pad Left/Right** (default)    
- **Start + D-Pad Up/Down**
- **A + X + D-Pad Left/Right**
- **A + B + X + Y + D-Pad Left/Right**

Left/Down decrement the VMU number, and Right/Up increment it. The page swap button combo swaps the virtual VMU instantly, so there's no adjustable duration option.

## Turbo

<div class="menu-screens">
<img src="/images/color-turbo-hkt-7700-single-stick-row-0-scroll-0-c0fe3428.png">
<img src="/images/color-turbo-features-on-row-0-scroll-0-d64a37b2.png">
</div>

Turbo can be enabled and disabled in this submenu. 

Please note that you need to wire up the [dedicated Turbo button](/hardware/turbo) for Turbo to function.

To activate it, hold the Turbo button and press one or more of the face buttons.

> [!NOTE]
> Turbo only works with the face buttons! (**ABCDXYZ**)

To deactivate it, hold the Turbo button again, and press the face button.

## SOCD

<div class="menu-screens">
<img src="/images/color-socd-hkt-7700-single-stick-row-0-scroll-0-b7ae9175.png">
<img src="/images/color-socd-enabled-1-mode-1-row-1-scroll-0-f3ed8994.png">
<img src="/images/color-socd-enabled-1-mode-4-row-0-scroll-0-2ad08840.png">
</div>

SOCD stands for "Simultaneous Opposing Cardinal Directions" and refers to a situation on a fightstick or custom controller where opposite directional inputs are pressed at the same time.

MaplePad offers a variety of **SOCD cleaning** modes to cater to the fighting game community.

For the following explanations of each SOCD mode, please assume that D-Pad Left was pressed and held first, and then D-Pad Right was pressed second.

- **Off** - no SOCD is applied. Dreamcast receives Left + Right
- **Neutral** - opposing directions (L/R, U/D) cancel. Dreamcast receives no input
- **Neutral/Up** - Left + Right cancel, but Up + Down produces Up. Dreamcast receives no input
- **Last Win** - the second direction overrides the first. Dreamcast receives Right
- **First Win** - the first direction overrides the second. Dreamcast receives Left

SOCD cleaning only applies to the D-Pad. It applies to both the primary and secondary D-Pad on controllers that use both, like the HKT-7500 and PantherDC.

SOCD can interact with the analog stick when the [Use Analog](/menu/device-identity#hkt-7300---arcade-stick) option is enabled for a supported controller personality, which allows the analog stick and D-Pad to simultaneously drive input.

## Autoreset

<div class="menu-screens">
<img src="/images/color-autoreset-features-on-row-0-scroll-0-76b28269.png">
</div>

In this menu, you can enable/disable autoreset, and configure the autoreset timeout between 2s and 510s. 

Autoreset is a community-requested feature that will automatically soft-reset the Dreamcast by sending an **ABXY+Start** button combo after a certain period of time has elapsed without user input. It's useful for custom arcade cabinets, to ensure the DC goes back into attract mode if players leave mid-game.

To use this feature, you must [wire together the Input Activity pins](/hardware/input) of all connected MaplePads.

> [!NOTE]
> You should offset the autoreset timeout on each connected MaplePad by 2s so they do not all spam the DC with autoreset signals at the same time (i.e. P1 100s, P2 102s, P3 104s, P4 106s.) In this scheme, only the MaplePad with the shortest timeout will ever send an autoreset signal.

## OLED

<div class="menu-screens">
<img src="/images/color-oled-hkt-7700-single-stick-row-1-scroll-0-84574c58.png">
<img src="/images/mono-oled-hkt-7700-single-stick-row-1-scroll-0-37dc1157.png">
</div>

This menu displays the current [OLED type](/hardware/oled), and also allows you to flip the OLED 180°.

## Status

<div class="menu-screens">
<img src="/images/color-status-hkt-7700-single-stick-row-0-scroll-0-b1fb49da.png">
<img src="/images/color-status-rtc-present-row-0-scroll-0-64f6be65.png">
</div>

The Status menu displays the MCU type (RP2040, RP2350A, RP2350B), the firmware version, and whether an RTC is connected.

If an [RTC is connected](/hardware/rtc), the date and time are also visible.

### Set Time & Date

<div class="menu-screens">
<img src="/images/color-status-rtc-present-row-4-scroll-0-d20f9fbf.png">
<img src="/images/color-date-time-editor-rtc-present-row-0-scroll-0-760ce751.png">
</div>

If an RTC is wired up, you will be able to set the date and time here. 

Use the D-Pad to change the values, press A to move from Date to Time, and press A again to finish. Pressing B at any time also exits the dialog.

> [!NOTE]
> Clock changes take effect immediately; because the RTC is external to MaplePad and stores the time and date inside itself, this is the one setting that isn't lost if you unplug without selecting Save & Exit in the main menu.
