# MaplePad VMU Manager

This is an [open source](https://github.com/mackieks/MaplePad-VMU-Manager/tree/main) Windows app written in Rust that enables seamless management of both local VMU dumps, and MaplePad virtual VMUs over USB.

Download the latest release [**HERE**](https://github.com/mackieks/MaplePad-VMU-Manager/releases/latest).

<div class="image-row">
<img src="/images/darkmode.png">
</div>

<div class="image-row">
<img src="/images/lightmode.png">
</div>

You can even use it to customize your VMUs' colors, enable the 3D "Real Mode" in the Dreamcast BIOS, and upload custom VMU icons, without losing your save games.

<div class="image-row">
<img src="/images/editor.png">
<img src="/images/editor2.png">
</div>

## Connecting to MaplePad

Place your MaplePad board into DFU mode, the same way you would when flashing new firmware:

1. With MaplePad unplugged from your PC and disconnected from the Dreamcast, press and hold its `BOOTSEL` button.
2. Plug MaplePad into the PC with a USB cable. You should see it enumerate as a new volume called `RPI-RP2` or `RP2350`. (You can release the `BOOTSEL` button now.)
3. Press `Refresh` in MaplePad VMU Manager. It should automatically detect MaplePad and display its 8 VMUs.

If you're using an RP2040 board and the app doesn't recognize MaplePad, you may need to install a USB driver. Please follow [the instructions in the official picotool repository](https://github.com/raspberrypi/picotool#zadig).

## Usage Tips

- Right-click on VMUs in the top panel and select `Edit Root Block` to change their colors, icons, etc. without reformatting them
- Right-click on VMUs in the top panel to export them (`Dump`) or replace them with a new VMU image (`Load`)
- You can copy and paste saves between VMUs using keyboard shortcuts or the GUI buttons 
- Click on the column headers in the middle panel to sort your save files by that column
- If you sort the list by `First Block`, and click on a save in the list, you can rearrange the saves using the Move Up and Move Down buttons
- All VMU image imports and exports are in the community accepted format which works in older tools and emulators

> [!NOTE]
> Click the red `Save Changes` button in the middle panel to save your changes before unplugging MaplePad! Click `Discard Changes` if you made a mistake or want to cancel.