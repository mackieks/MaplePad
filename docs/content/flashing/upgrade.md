# Upgrading from v1.5

**MaplePad 2.0 changes the format of virtual VMUs stored in flash.**

When you flash a MaplePad v1.5 board with MaplePad 2.0, it will auto-detect the old VMUs, and spend a minute or two converting all VMUs from the old format to the new format. 

**All your save files, icons, and other VMU contents are preserved.**

While this process is happening, the OLED will stay black. When the migration is complete, the MaplePad logo will appear on the OLED. Please do not unplug MaplePad until the migration is complete.

> [!WARNING] 
> An OLED wired with the old MaplePad v1.5 wiring will **NOT** work once you flash MaplePad v2.0. Please rewire the OLED before reflashing, otherwise you'll have no way to know whether VMU migration is complete (besides waiting like 5 minutes to be absolutely sure)

**The VMU migration tracks its own progress and will auto-resume on the next boot if you accidentally unplug or otherwise interrupt it, so your saves are safe no matter what.** 

If you don't want to rewire the OLED beforehand, or are just particularly worried about your VMU save files, please use the [MaplePad VMU Manager PC app](/manager/) to backup your saves before upgrading. The app supports every MaplePad firmware version.

*** 

*Why was the VMU format changed?* 

- MaplePad v1.5 and earlier stored all Maple data in the more intuitive "specification order", as opposed to wire order, and had to flip every 4 bytes of every packet when sending or receiving. This was inelegant and incurred a performance hit.
- MaplePad v2.0 "fixes" this by storing *everything* (prebuilt packets, VMU root blocks, save files, etc.) in "wire order", so no byte swapping is required when receiving or transmitting → better performance & lower response time. The downside is a one-time migration when upgrading.