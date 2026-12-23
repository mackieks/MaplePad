# MaplePad code style

These rules exist so anyone can open a file, see what it does and change a value
without tracing through layers of helpers. Following the conventions keeps the code
consistent; the hardware and core rules prevent real bugs.

## The short version

- Plain procedural C: functions, structs, enums, fixed arrays and
  module-owned static state. No C++, no `malloc`, no frameworks.
- Name things for what they do, and put meaningful values where a reader
  can see them.
- Keep core 1 to the Maple loop. Share state between cores only in the
  ways listed under [Cores and shared state](#cores-and-shared-state).
- Run the formatter and build all three targets before committing (see
  [Before you commit](#before-you-commit)).

## Naming

| What | Style | Examples |
| --- | --- | --- |
| Functions | `camelCase`; public ones start with their module | `displayPutString`, `settingsWriteFlash`, `vmuLcdRenderPending` |
| Variables, parameters, struct fields | `camelCase` | `lastRtcPollUs`, `flashData.sys.autoResetTimer2s` |
| Types (structs, enums, typedefs) | `PascalCase`, no `_t`/`_e`/`_s` suffix | `AxisSettings`, `MapleReplyHistory` |
| Macros, enum constants | `UPPER_SNAKE_CASE` | `MAPLE_AXIS_CENTER`, `PERIPHERAL_VMU` |

Treat acronyms and chip names as words: `vmuLcdInitReplies`, `i2sStart`,
`ssd1306Flush`, `mapleFrameReadLe32`.

Exceptions:

- Maple wire packets keep Sega's names: PascalCase fields (`Header.NumWords`,
  `FuncData`) and register names like `CTRL`, `POW` and `VSet0`. So do the
  static reply buffers built from them (`InfoPacket`, `PuruPuruDataPacket`).
- Pico SDK functions keep the SDK's snake_case, and so do pioasm's PIO
  program helpers (`maple_tx_program_init`). An SDK call stands out from
  MaplePad code, which is the point.
- The vendored Pickaxes library and the generated font tables keep their own
  names.

Name functions for their effects. A `get`/`is`/`has` function only answers
a question. `read` acquires input, `draw` draws, `build` fills a packet,
`queue` hands work to later, and `write`/`flush` persist or transfer.
Don't use `service`, `handle`, `process` or a bare `update` as an umbrella for
unrelated work. If a call can block, write flash or open the menu, the name
should say so (`runMenuIfComboHeld`, not `checkMenuCombo`).

Put units in names when they aren't obvious: `Us`, `Ms`, `2s`, `250ms`.

## Values and constants

Name a literal when it:

- appears in more than one place
- is a bit in a persisted settings byte (`STICK2_ACQUIRE`)
- is a time interval or rate (`RUMBLE_TIMER_INTERVAL_US`)
- indexes a fixed array whose slots mean something (`buttonInfos[BUTTON_Z]`)

A one-off pixel position or a protocol byte is fine inline, with a short
comment if its purpose isn't obvious. When a range is mapped, keep the input
and output limits visible rather than hiding them in compressed arithmetic.

## Packets and wire data

- Build packets with one named assignment per field, or a designated
  initializer for fixed records like DeviceInfo. Don't hide fields in
  all-arguments builder functions or opaque byte arrays.
- Keep size and offset `_Static_assert`s next to wire structs.
- Replies are stored in final wire byte order. Byte-swap visibly at the
  assignment (`__builtin_bswap16`) when a field needs it.
- Never cast an unaligned received payload to a multibyte type. Validate the
  length first, then use `memcpy` or the `maple_frame.h` helpers.
- A reply buffer must not change until `mapleTransportTransmit` returns.
- Compare changed packets byte for byte with a capture from real hardware.

## Formatting

`clang-format` with the repository `.clang-format` handles indentation
(two spaces), K&R braces with each function's brace on its own line, and
braces on every `if`/`else`/loop body. Generated assets and captured fixtures
are listed in `.clang-format-ignore`. Data tables inside code files sit between
`// clang-format off` and `// clang-format on`.

The formatter doesn't decide these:

- Keep each `if`/`while`/`for`/`switch` condition on one line. If it gets
  hard to read, name the parts as local `bool`s.
- Separate distinct steps with a blank line: validate, read inputs,
  calculate, build, publish, draw, save. Keep tightly related assignments
  together.
- Use `(void)` for empty parameter lists, `true`/`false` for `bool`, and
  `while (true)` for forever loops. Declare one variable per line, and don't
  shadow an outer name.
- A simple ternary is fine; expand nested ones into `if`/`else`.
- Don't chain actions through `&&`/`||`. Write the steps and the failure
  paths in order.

## Comments

Comments explain why: intent, hardware quirks, protocol oddities, timing and
which core owns something. They read like a colleague explaining the code:

```c
// the page button has its own toggle and interrupt
if (!flashData.sys.pageComboEnable) {
  return;
}
```

- Start with a lowercase letter, except for identifiers and proper names
  (DMA, Maple).
- **Never end a comment with a period.** A `?` or `!` is fine when it fits.
- Prefer a one-line `//` above the block. Use an inline comment for a
  short per-line detail, like a pin's polarity.
- Don't restate the code ("set the frequency"). Do explain a surprising value.
- No commented-out code. A development toggle becomes a named switch, like
  `FORCE_SETTINGS_RESET` in `main.c`.

Public headers document a function's contract when it blocks, writes flash,
touches hardware, runs on a specific core or from an interrupt, or returns
more than plain success. Say whether success means done, prepared or only
queued.

## Hardware setup

- Board GPIO, bus setup and startup delays live visibly in `main()`.
  Physical pins live in `board.h`, and peripheral constants in their driver
  headers.
- A detect or probe function only checks presence. It doesn't initialize a
  bus or change pins.
- Claim PIO, DMA and spin locks in an init function that's called at
  startup, never on first use.
- Keep settings copying, transform rebuilding, GPIO role changes and reply
  building as separate calls.
- Keep processor-specific `#if` branches beside the pin or capability they
  decide.

## Cores and shared state

**Core 1** runs only the Maple loop in `maple.c`: receive, dispatch, answer.
It never draws, writes flash, sleeps or waits on core 0. **Core 0** runs
everything else: the display, the menu, flash writes, the RTC and motor PWM.
An interrupt stays on the core that set it up.

Share state between cores, or with an interrupt, only these ways:

1. **One value of 32 bits or less** (a flag, counter or timestamp): use
   `__atomic_load_n`/`__atomic_store_n`. Use release/acquire when the value
   tells the other side that other data is ready. Only one side writes it.
2. **Several fields shared between cores**: take the module's spin lock
   (`spin_lock_blocking`), copy in or out, and unlock. Never hold it across
   flash, display or bus work.
3. **Several fields shared with an interrupt on the same core** (the mic
   sample queue): `save_and_disable_interrupts` around the short section.
   Flash erase/program also runs with interrupts off. Nothing else does.

Settings and derived tables that core 1 reads are changed only while Maple is
paused (`mapleRequestPause` … `mapleResume`); the pause handshake carries
the ordering. `vmu.c`'s per-sector sequence count is the one documented
exception: it lets core 0 snapshot a sector without blocking core 1. A bare
`volatile` is for hardware registers, not shared state, and a 64-bit value
must never be shared, because RP2040 can't load it atomically.

## Memory

- Fixed storage only. Don't add packet-sized copies or double buffers without
  a reason. RP2040 RAM is about 91% used.
- The firmware runs from RAM (`copy_to_ram`). Flash-only assets (the BIOS
  icons, both splash images and the menu font) are read only on core 0, with
  Maple stopped.

## Files

- `main.c` holds startup and the ordered core-0 loop. `maple.c` holds
  request routing, the core-1 loop and each slot's DeviceInfo.
- `src/maple/` is generic framing, transport and PIO. It knows nothing about
  menus, settings or controllers.
- Each module owns its replies and behavior. The controller personalities in
  `src/controllers/` are plain const records.
- In large files, order things as: includes, types and constants, data,
  public entry points, then helpers. Group by responsibility, not by date.
- Every header has `#pragma once` and includes what it needs.

## Before you commit

1. Run `clang-format -i` on the changed C files.
2. Build all three targets: RP2040 (`rp2040`/`pico`), RP2350A
   (`rp2350-arm-s`/`pico2`) and RP2350B
   (`rp2350-arm-s`/`weact_studio_rp2350b_core`). See [AGENTS.md](AGENTS.md)
   for the commands.
3. Keep Maple wire bytes, PIO timing, the flash layout and core ownership
   unchanged unless that's the point of the change. Note any hardware checks
   still needed.
