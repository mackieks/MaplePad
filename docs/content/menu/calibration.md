# Calibration

Use the Calbration menu to set up analog inputs like sticks and triggers.

> [!NOTE]
> If you've selected a controller personality (device type) with no analog axes, the Calibration menu will not be visible. 

<div class="menu-screens">
<img src="/images/color-calibration-hkt-7700-second-stick-acquire-row-0-scroll-0-05452604.png">
</div>

Calibration is **MANDATORY** for sticks and triggers to function properly. Do not skip it! A large warning will appear on the splashscreen if calibration is incomplete.

<div class="image-row">
<img src="/images/mono-splash-analog-axes-uncalibrated-row--1-scroll-0-4abfbd6e.png">
<img src="/images/color-splash-analog-axes-uncalibrated-row--1-scroll-0-48102ee2.png">
</div>

## Sticks

Each analog stick has its own Stick menu. 

> [!NOTE] 
> Dual analog stick mode requires 6 ADC channels, and is only available on RP2350B! <br><br> PantherDC mode is also only available on RP2350B!

<div class="menu-screens">
<img src="/images/color-stick-1-hkt-7700-single-stick-row-0-scroll-0-16d1c821.png">
<img src="/images/color-stick-1-hkt-7700-single-stick-row-8-scroll--3-13e13bb4.png">
<img src="/images/color-stick-1-hkt-7700-single-stick-row-13-scroll--7-33286fdb.png">
</div>

### Stick Test

The advanced stick tester visualizes deadzones, the gate geometry, and responsiveness with a rolling buffer of samples. Dot color indicates movement speed.

<div class="menu-screens">
<img src="/images/stick-test.gif">
</div>

The hex readouts on the right indicate the per-axis max (up), center (cross), and min (down) values measured during calibration.

The fourth value is the current axis' raw ADC value. The last two-digit value is the output value, post-scaling, sent over Maple.

### Calibrate

To calibrate a stick, just follow the on-screen instructions. 
<div class="menu-screens">
<img src="/images/color-stick-1-calibration-stage-1-row--1-scroll-0-78993b9c.png">
<img src="/images/color-stick-1-calibration-stage-3-row--1-scroll-0-2b263819.png">
</div>
The purpose of the calibration routine is to record the stick's center, min, and max values. Stick "orientation" and X/Y axis mapping is controlled separately, by the Invert and Swap toggles.

### Stick Deadzones

The stock deadzones work for most sticks, but you may need to increase them for small carbon wiper sticks (Nintendo Switch, etc.) or noisy/jittery sticks.

<div class="menu-screens">
<img src="/images/color-stick-1-deadzones-hkt-7700-single-stick-row-0-scroll-0-b5b5e6d8.png">
<img src="/images/color-stick-1-deadzones-hkt-7700-single-stick-row-2-scroll--2-6f83294b.png">
</div>

##### Deadzone Shape
<div class="menu-screens">
<img src="/images/deadzone-shape-dark.svg" width="500">
</div>

- Radial = circular region applied on both axes
- Axial = linear region applied to each axis separately

##### Deadzone Mode
- Scale = Stick active region scales smoothly along travel, guaranteeing full continuous output range
- Snap = Stick active region matches physical stick position, and jumps to full output when deadzone is reached *(discontinuous!)*

#### Stick Inner Deadzone

The **Inner Deadzone** is a region around the stick's center position that produces no output. The larger the Inner Deadzone, the more initial movement it takes to produce a signal on the stick (i.e. reduces initial sensitivity.) The Inner Deadzone is useful for filtering out jitter so the stick doesn't activate when idle.

<div class="menu-screens">
<img src="/images/color-stick-1-editors-radial-inner-default-idle-row--1-scroll-0-f0927841.png">
<img src="/images/color-stick-1-editors-axial-inner-default-idle-row--1-scroll-0-8265053a.png">
</div>

#### Stick Outer Deadzone

The **Outer Deadzone** is a region around the stick's maximum deflection that always produces the maximum output value. The larger the Outer Deadzone, the less stick deflection it takes to reach the maximum output value. The Outer Deadzone is useful for ensuring max cardinals are achieved consistently.

<div class="menu-screens">
<img src="/images/color-stick-1-editors-radial-outer-default-idle-row--1-scroll-0-70a9b5d6.png">
<img src="/images/color-stick-1-editors-axial-outer-default-idle-row--1-scroll-0-2eb7230a.png">
</div>

### Stick Mode and Threshold

- Analog Mode: Normal continuous analog output
- Digital Mode: Stick behaves like a D-pad, with a single adjustable radial activation threshold

Threshold is only applicable when the stick is set to Digital Mode. Adjust it to control how much stick deflection is required for the stick output to activate.

<div class="menu-screens">
<img src="/images/color-stick-1-editors-radial-threshold-default-idle-row--1-scroll-0-f775184e.png">
</div>

### Sensitivity

This is a Steam Input style gamma function to adjust how quickly the stick output ramps up.

- **Linear**: 1:1 mapping
- **Aggressive**: Stick output ramps up faster initially, then slows down
- **Relaxed**: Stick output ramps up slowly initially, then speeds up

<div class="menu-screens">
<img src="/images/response-curves-dark.svg">
</div>

### Gate Shape

<div class="menu-screens">
<img src="/images/color-stick-1-analog-gate-0-mode-0-row-8-scroll--7-415a1fd7.png">
<img src="/images/color-stick-1-hkt-7700-single-stick-row-8-scroll--7-103f19ed.png">
<img src="/images/color-stick-1-analog-gate-2-mode-0-row-8-scroll--7-124984a7.png">
</div>

The optional virtual gate feature forcibly remaps the stick output to a circular or square output. 

Setting Gate to `Circle` will produce an accurate Dreamcast output range, which is very important in many games with analog movement like Blue Stinger and Sonic Adventure. This is particularly critical if you're reusing an analog stick with a square or octagonal gate (GameCube, Classic Controller, etc.)

Setting Gate to `None` will allow the original physical gate and other properties of your analog stick to dictate the output shape the Dreamcast sees. 

> [!WARNING]
> Even circular analog stick gates, such as those on Xbox controllers, do ***not*** produce perfectly circular output. This can cause movement issues in some games. `Circle` is *strongly* recommended.

### Gate Mode

When Gate is set to Square, use Gate Mode to control how the gate remapping is applied.

- **Clamp**: gate is treated as a real, physical restriction, so the output only reaches ~71% of the max value. *Breaks retail games; only for power users.*
- **Scale**: output is scaled to always achieve full-scale cardinals. The output exceeds the real stick's physical gate.

This functionality is not particularly useful outside of testing or homebrew.

<div class="menu-screens">
<img src="/images/gate-mode-dark.svg">
</div>

### Invert X

Inverts output range of the stick's X-axis. Enable this if the stick moves left when you press right.

### Invert Y

Inverts output range of the stick's Y-axis. Enable this if the stick moves down when you press up.

### Swap X & Y

Swaps the X and Y axes in software. This is useful if you mounted your analog stick at a 90° or 270° offset, or wired it up incorrectly.

## Triggers

The analog triggers have their own Triggers menu.

<div class="menu-screens">
<img src="/images/color-triggers-hkt-7700-single-stick-row-1-scroll-0-3c99a894.png">
<img src="/images/color-triggers-hkt-7700-single-stick-row-13-scroll--5-7afe2d67.png">
</div>

### Calibrate

To calibrate the triggers, just follow the on-screen instructions. 
<div class="menu-screens">
<img src="/images/color-trigger-calibration-stage-1-row--1-scroll-0-52656ecd.png">
<img src="/images/color-trigger-calibration-stage-2-row--1-scroll-0-4701186c.png">
</div>
The purpose of the calibration routine is to record the trigger's min and max values. Trigger L/R axis mapping is controlled separately, by the Swap toggle.

### Trigger Deadzones

The stock deadzones work for most triggers, but you may need to increase them for small carbon wiper triggers or noisy/jittery triggers.

<div class="menu-screens">
<img src="/images/color-trigger-deadzones-hkt-7700-single-stick-row-0-scroll-0-17d619c2.png">
</div>

##### Deadzone Mode
- Scale = Trigger active region scales smoothly along travel, guaranteeing full continuous output range
- Snap = Trigger active region matches physical trigger position, and jumps to full output when deadzone is reached *(discontinuous!)*

#### Trigger Inner Deadzone

The **Inner Deadzone** is a region around the trigger's rest position that produces no output. The larger the Inner Deadzone, the more initial movement it takes to produce a signal on the trigger (i.e. reduces initial sensitivity.) The Inner Deadzone is useful for filtering out jitter so the trigger doesn't activate when idle.

<div class="menu-screens">
<img src="/images/color-trigger-editors-radial-inner-default-idle-row--1-scroll-0-5ec578e9.png">
</div>

#### Trigger Outer Deadzone

The **Outer Deadzone** is a region around the trigger's maximum deflection that always produces the maximum output value. The larger the Outer Deadzone, the less trigger deflection it takes to reach the maximum output value. The Outer Deadzone is useful for ensuring max values are achieved consistently.

<div class="menu-screens">
<img src="/images/color-trigger-editors-radial-outer-default-idle-row--1-scroll-0-c79b42be.png">
</div>

### Trigger Mode and Threshold

- Analog Mode: Normal continuous analog output
- Digital Mode: Trigger behaves like a button, with a single adjustable activation threshold

Threshold is only applicable when the trigger is set to Digital Mode. Adjust it to control how much trigger deflection is required for the trigger output to activate.

<div class="menu-screens">
<img src="/images/color-trigger-editors-radial-threshold-default-idle-row--1-scroll-0-c52ec771.png">
</div>

### Sensitivity

This is a Steam Input style gamma function to adjust how quickly the trigger output ramps up.

- Linear: 1:1 mapping
- Aggressive: Trigger output ramps up faster initially, then slows down
- Relaxed: Trigger output ramps up slowly initially, then speeds up

<div class="menu-screens">
<img src="/images/response-curves-dark.svg">
</div>

### Invert L

Inverts output range of the L trigger. Enable this if the trigger reads pressed when you release it.

### Invert R

Inverts output range of the R trigger. Enable this if the trigger reads pressed when you release it.

### Swap L & R

Swaps the L and R axes in software. This is useful if you wired them up incorrectly.
