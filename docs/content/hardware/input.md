# Autoreset

This is a community-requested feature that will automatically soft-reset the Dreamcast by sending an **ABXY+Start** button combo after a certain period of time has elapsed without user input. It's useful for custom arcade cabinets, to ensure the DC goes back into attract mode if players leave mid-game.

To use this feature, you must wire together the `Input Activity` pin of all connected MaplePads so they can tell each other when they receive input. (This is so activity on P2/P3/P4 prevents P1 from softresetting the console, and vice versa.) 

You can enable/disable and configure the autoreset timeout between 2s and 510s [in the menu](/menu/other-settings#autoreset). 

> [!NOTE]
> You should offset the autoreset timeout on each connected MaplePad by 2s so they do not all spam the DC with autoreset signals at the same time (i.e. P1 100s, P2 102s, P3 104s, P4 106s.) In this scheme, only the MaplePad with the shortest timeout will ever send an autoreset signal.

## Pin Table

<InputTable />

> [!NOTE]
> Connect the Input Activity pin of every MaplePad that is connected to the Dreamcast together (P1, P2, P3 and P4). If you don't do this, activity on one controller won't prevent the others from soft-resetting the console!

## Pinouts

<Pinouts board="pico1" title="Purple/Black USB-C Pico" input />

<Pinouts board="weact-rp2350b-dual-row" title="WeAct RP2350B" input />

<Pinouts board="rp2350b-compact-castellated" title="SpotPear RP2350B" input />
