# FF8 Analog Movement Patch

**Note: To the best of my knowledge, this is currently not legal for speedrunning.**

Gives Final Fantasy VIII (2013 Steam release, currently only tested with `FF8_EN.exe`) 360-degree analog stick movement instead of the 8-way digital movement the vanilla PC port is stuck with.

## Source work & credit

This is **not** a new discovery. [FFNx](https://github.com/julianxhokaxhiu/FFNx)
already ships this exact feature for FF8 (PR #632, "Enable support for 360°
analog movement"), always-on, as part of a much larger graphics/audio/QoL
overhaul. This project extracts _just_ that one patch into a small,
standalone DLL, for people who want the analog movement fix without the
rest of FFNx.

If you also want FFNx's other improvements (widescreen, upscaled models,
external music, etc.), just install FFNx instead - it includes this fix
already and this project is not necessary for you.

## How to Install

1. Download the latest `AF3DN.P` from the [Releases](https://github.com/ff8-speedruns/analog-mod/releases/latest) page.
1. Go to your FF8 Steam install folder (Steam library → right-click
   FINAL FANTASY VIII → Manage → Browse local files).
1. Rename the existing `AF3DN.P` to `AF3DN_orig.dll`. **Keep it** - this
   patch forwards everything it doesn't touch straight through to it, so
   the game needs it to still be present under that name.
1. Copy the newly-built `AF3DN.P` into that folder.
1. Launch the game as normal.

To uninstall: delete the new `AF3DN.P`, rename `AF3DN_orig.dll` back to
`AF3DN.P`.

A log file (`ff8_analog_movement.log`) is written next to `FF8_EN.exe`
confirming the build was detected and which hooks were installed - check
it first if movement doesn't feel analog in-game.

## Compatibility

Verified against the english Steam build specifically, looking for someone to test on FR.

Note: The exact bytes at the game's own version-check locations matched FFNx's
"FF8 1.2 US English (Nvidia)" signature. French/German/Spanish/
Italian/Japanese 1.2 builds are wired up in `externals.cpp` using the same
addresses and branch logic FFNx uses for those localizations, but those
paths are ported from FFNx's source, and haven't been checked specifically in this project yet.
If you're on a non-english version it doesn't work, check `ff8_analog_movement.log` first.

Not compatible with FFNx itself (both replace the same file) or with any
other AF3DN.P-replacing mod.

## How it works

FF8's PC engine already has an internal code path that reads a raw
analog stick value (left over from the original PSX release's analog-pad
support). On the vanilla Steam build that path is effectively dead with a
modern controller - movement always ends up snapped to 8 directions. This
patch finds two existing internal functions (the field input handler and
the world map input handler) and redirects a handful of `CALL` instructions
inside them - the ones that originally fetched an analog-axis value - to
a function that returns the real stick position instead. Everything
else about how the game turns that value into movement is the game's own,
untouched code.

## Build

Requires Visual Studio (Desktop C++ workload) and CMake, both of which
ship together if you install the "Desktop development with C++" workload.

```
cmake -B build -A Win32
cmake --build build --config Release
```

This produces `build/Release/AF3DN.P`.

## License

GPLv3 (see `LICENSE.TXT`). This is a derivative work of
[FFNx](https://github.com/julianxhokaxhiu/FFNx) by Julian Xhokaxhiu, Aali132,
quantumpencil, Maxime Bacoux, myst6re, Chris Rizzitello, John Pritchard and
contributors, licensed GPLv3. Specifically ported from FFNx:

- The hooking primitives (`src/patch.cpp`) - a trimmed copy of
  `FFNx/src/patch.cpp`'s `replace_call`/`get_relative_call`/`get_absolute_value`.
- The address-resolution chain and version-detection signatures
  (`src/externals.cpp`) - ported from `FFNx/src/common.cpp`'s `get_version()`
  and `FFNx/src/ff8_data.cpp`'s `ff8_find_externals()`.
- The specific hook offsets, the world-map D-pad-clearing logic, and the
  full DirectInput/XInput gamepad-status bridge (`src/hooks.cpp`) - ported
  from FFNx's PR #632 (`FFNx/src/ff8_opengl.cpp`:
  `ff8_get_analog_value`/`ff8_get_analog_value_wm`/`ff8_init_gamepad`/
  `ff8_update_gamepad_status` and their hook install sites), plus the
  additional DirectInput/XInput address-resolution steps those hooks
  needed (`src/externals.cpp`).
- The XInput wrapper (`src/gamepad.h`/`.cpp`) and DirectInput8 wrapper
  (`src/joystick.h`/`.cpp`) - near-verbatim ports of FFNx's
  `src/gamepad.h`/`.cpp` and `src/joystick.cpp` (itself credited there to
  https://bell0bytes.eu/directinput/), with force-feedback/vibration
  output dropped (out of scope here) and the game-window/HINSTANCE lookup
  adapted since this project doesn't have FFNx's own window-creation hook.

Everything else here (the DLL-forwarding approach via `src/exports.cpp`,
the build files) was written for this project, but remains GPLv3 as a
derivative work of the above.
