# FF8 Controller Patches

Note: To the best of my knowledge, these patches are currently **not legal** for speedrunning.

Gives Final Fantasy VIII (2013 Steam release, currently only tested with `FF8_EN.exe`) 360-degree analog stick movement instead of the 8-way digital movement the vanilla PC port is stuck with.

This repo builds **two independent DLLs** from the same source, install one or the other, never both:

- **`AF3DN_analog_movement.P`** - the full patch (analog movement + background inputs).
- **`AF3DN_background_input.P`** - ONLY the input-backend swap with no analog-movement hooks installed (background input only).

Both install the same way: rename whichever one you want to `AF3DN.P` (see "How to Install").

## Source work & credit

This is **not** a new discovery. [FFNx](https://github.com/julianxhokaxhiu/FFNx) already ships this exact feature for FF8 (PR #632, "Enable support for 360° analog movement"), always-on, as part of a much larger graphics/audio/QoL overhaul. This project extracts _just_ that one patch into a small, standalone DLL, for people who want the analog movement fix without the rest of FFNx.

If you also want FFNx's other improvements (widescreen, upscaled models, external music, etc.), just install FFNx instead - it includes this fixalready and this project is not necessary for you.

## How to Install

1. Download the latest `AF3DN_analog_movement.P` (full patch) **OR** `AF3DN_background_input.P` (just the background-input, no analog movement) from the [Releases](https://github.com/ff8-speedruns/controller-patches/releases/latest) page.
1. Go to your FF8 Steam install folder (Steam library → right-click FINAL FANTASY VIII → Manage → Browse local files).
1. Rename the existing `AF3DN.P` to `AF3DN_orig.dll`. **Keep it in that folder**. The patch forwards everything it doesn't touch straight through to the original file.
1. Rename whichever file you downloaded to `AF3DN.P` and copy it into that folder.
1. Turn off Steam controller inputs for FF8 (Steam library → right-click FINAL FANTASY VIII → Properties → Controller → Change dropdown to `Disable Steam Input`).
1. Launch the game as normal.

To uninstall: delete the new `AF3DN.P`, rename `AF3DN_orig.dll` back to`AF3DN.P`.

A log file (`ff8_analog_movement.log` or `ff8_background_input.log`, matching whichever variant you installed) is written next to `FF8_EN.exe` confirming the build was detected and which hooks were installed - check it first if something doesn't feel right in-game.

## Compatibility

Verified against the english Steam build specifically, looking for someone to test on FR.

Note: The exact bytes at the game's own version-check locations matched FFNx's "FF8 1.2 US English (Nvidia)" signature. French/German/Spanish/Italian/Japanese 1.2 builds are wired up in `externals.cpp` using the same addresses and branch logic FFNx uses for those localizations, but those paths are ported from FFNx's source, and haven't been checked specifically in this project yet. If you're on a non-english version it doesn't work, check the log file first (see "How to Install").

Not compatible with FFNx itself (both replace the same file) or with any other AF3DN.P-replacing mod.

## How it works

FF8's PC engine already has an internal code path that reads a raw analog stick value (left over from the original PSX release's analog-pad support). On the vanilla Steam build that path is effectively dead with a modern controller - movement always ends up snapped to 8 directions. This patch finds two existing internal functions (the field input handler and the world map input handler) and redirects a handful of `CALL` instructions inside them - the ones that originally fetched an analog-axis value - to a function that returns the real stick position instead. Everything else about how the game turns that value into movement is the game's own, untouched code.

### The other half: DirectInput vs. XInput, and background input

The 7-hook analog patch above isn't enough on its own. FF8's native input code only ever reads controllers through **DirectInput**. Most modern controllers - Xbox-style pads included - only expose an **XInput** interface, with no legacy DirectInput joystick descriptor at all. DirectInput (and anything built on it, including FF8's own native code) can't see a controller like that, digital buttons and D-pad included, independent of the analog patch entirely.

So both DLLs also fully replace the game's own DirectInput gamepad-status function with one that reads XInput first, falling back to real DirectInput enumeration only for controllers with no XInput interface at all (older wheels, joysticks, fightsticks, some PS-style pads), writing the result into the exact struct the game's own untouched button/D-pad code already reads from.

This is also where background input comes from, and it's not something either DLL adds on purpose - it's an unavoidable consequence of the swap. FF8 natively acquires its controller with DirectInput's `DISCL_FOREGROUND` cooperative level, which only lets the game read the device while its window has focus. XInput has no equivalent concept at all - `XInputGetState()` returns a controller's real state to any process, focused or not, always. Once a controller is going through XInput instead of DirectInput, focus-gating is simply gone; there's no separate flag governing it one way or the other.

## Build

Requires Visual Studio (Desktop C++ workload) and CMake, both of which ship together if you install the "Desktop development with C++" workload.

```
cmake -B build -A Win32
cmake --build build --config Release
```

This produces both `build/Release/AF3DN_analog_movement.P` and `build/Release/AF3DN_background_input.P` - see "How to Install" for which one to use.

## License

GPLv3 (see `LICENSE.TXT`). This is a derivative work of [FFNx](https://github.com/julianxhokaxhiu/FFNx) by Julian Xhokaxhiu, Aali132,
quantumpencil, Maxime Bacoux, myst6re, Chris Rizzitello, John Pritchard and contributors, licensed GPLv3. Specifically ported from FFNx:

- The hooking primitives (`src/patch.cpp`) - a trimmed copy of `FFNx/src/patch.cpp`'s `replace_call`/`get_relative_call`/`get_absolute_value`. - The address-resolution chain and version-detection signatures (`src/externals.cpp`) - ported from `FFNx/src/common.cpp`'s `get_version()` and `FFNx/src/ff8_data.cpp`'s `ff8_find_externals()`.
- The specific hook offsets, the world-map D-pad-clearing logic, and the full DirectInput/XInput gamepad-status bridge (`src/hooks.cpp`) - ported from FFNx's PR #632 (`FFNx/src/ff8_opengl.cpp`: `ff8_get_analog_value`/`ff8_get_analog_value_wm`/`ff8_init_gamepad`/ `ff8_update_gamepad_status` and their hook install sites), plus the additional DirectInput/XInput address-resolution steps those hooks needed (`src/externals.cpp`).
- The XInput wrapper (`src/gamepad.h`/`.cpp`) and DirectInput8 wrapper (`src/joystick.h`/`.cpp`) - near-verbatim ports of FFNx's `src/gamepad.h`/`.cpp` and `src/joystick.cpp` (itself credited there to https://bell0bytes.eu/directinput/), with force-feedback/vibration output dropped (out of scope here) and the game-window/HINSTANCE lookup adapted since this project doesn't have FFNx's own window-creation hook.

Everything else here (the DLL-forwarding approach via `src/exports.cpp`, the build files) was written for this project, but remains GPLv3 as a derivative work of the above.
