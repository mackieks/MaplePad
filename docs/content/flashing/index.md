# Flashing

> [!NOTE]
> It's highly recommended to wire up an [OLED](/hardware/oled) before flashing the MaplePad firmware. <br><br>The OLED is the easiest way to confirm your board has been flashed correctly.

1. Download the [latest MaplePad UF2](https://github.com/mackieks/MaplePad/releases/latest) from the GitHub repo's Releases section.
2. With the RP2040/RP2350 board unplugged from your PC and disconnected from the Dreamcast, press and hold its `BOOTSEL` button.
3. Plug the RP2040/RP2350 board into the PC with a USB cable. You should see it enumerate as a new volume called `RPI-RP2` or `RP2350`. (You can release the `BOOTSEL` button now.)
4. Drag and drop the UF2 file you downloaded in Step 1 onto the drive.
5. Wait until the MaplePad logo appears on the OLED before unplugging the RP2040/RP2350 board.

> [!WARNING] WARNING - FIRST TIME FLASH
> The first time you flash a blank Pico/Pico 2 with MaplePad, it will format all eight virtual VMUs. This can take a few seconds, and the OLED will remain blank until it's complete. <br><br>
> Once the OLED turns on with the MaplePad logo, it's safe to unplug MaplePad. If you don't have an OLED wired up, wait 30 seconds to be extra safe. <br><br>
> You can always [nuke the board's flash](https://github.com/polhenarejos/pico-universal-flash-nuke/releases/latest) and reflash MaplePad, or reformat VMUs in the Dreamcast's BIOS or with the MaplePad VMU Manager PC application if anything goes wrong.

> [!CAUTION] 
> Don't plug MaplePad into your PC while it's connected to the Dreamcast. Without additional circuitry, your PC will backfeed 5V into the Dreamcast, which may damage both your PC and the Dreamcast.

If you're upgrading an existing MaplePad v1.5 board, please see the next section.