# FF8 Controller Patches

**Note:** to the best of my knowledge, not legal for speedrunning.

Four alternate `AF3DN.P` drivers for Final Fantasy VIII (2013 Steam release, `FF8_EN.exe`). Install **one**, never more than one.

| File | Behavior |
|---|---|
| `AF3DN_background_input.P` | Accepts controller input even while the game window is unfocused. |
| `AF3DN_analog_movement.P` | Background input + real 360° analog stick movement (field/world map), instead of 8-way digital. |
| `AF3DN_turbo.P` | Background input + turbo: holding Cross/Circle/Square/Triangle rapid-fires it. Not directions. |
| `AF3DN_analog_turbo.P` | Background input + analog movement + turbo. |

## Install

1. Download the one file you want from [Releases](https://github.com/ff8-speedruns/controller-patches/releases/latest).
2. Open your FF8 Steam install folder (Steam → FINAL FANTASY VIII → Manage → Browse local files).
3. Rename the existing `AF3DN.P` to `AF3DN_orig.dll`. Keep it there — the patch forwards everything else through to it.
4. Rename your downloaded file to `AF3DN.P` and copy it into that folder.
5. Steam → FINAL FANTASY VIII → Properties → Controller → set to `Disable Steam Input`.
6. Launch the game normally.

**Uninstall:** delete `AF3DN.P`, rename `AF3DN_orig.dll` back to `AF3DN.P`.

A log file next to `FF8_EN.exe` (`ff8_background_input.log`, `ff8_analog_movement.log`, `ff8_turbo.log`, or `ff8_analog_turbo.log`, matching whichever you installed) confirms the build was detected and which hooks loaded — check it if something's off.

## Compatibility

Verified on the English Steam build. Not compatible with FFNx or any other `AF3DN.P`-replacing mod (same file). French/German/Spanish/Italian/Japanese builds are wired up but unverified — check the log file if one doesn't work.

## Turbo rate

Fixed 50/50 duty cycle, same for all 4 buttons. To change it, edit `kTurboHalfPeriodFrames` in `src/hooks.cpp` (1 = fastest) and rebuild.

## Build

Requires Visual Studio (Desktop C++ workload) and CMake.

```
cmake -B build -A Win32
cmake --build build --config Release
```

Outputs all four DLLs to `build/Release/`.

## How it works

FF8's PC engine already has an internal code path that reads a raw analog stick value (left over from the original PSX release's analog-pad support). On the vanilla Steam build that path is effectively dead with a modern controller - movement always ends up snapped to 8 directions. This patch finds two existing internal functions (the field input handler and the world map input handler) and redirects a handful of `CALL` instructions inside them - the ones that originally fetched an analog-axis value - to a function that returns the real stick position instead. Everything else about how the game turns that value into movement is the game's own, untouched code.

FF8's native input code only ever reads controllers through **DirectInput**. Most modern controllers (e.g. Xbox-style pads) only expose an **XInput** interface, with no legacy DirectInput joystick descriptor at all. DirectInput (and anything built on it, including FF8's own native code) can't see a controller like that, so both DLLs also fully replace the game's own DirectInput gamepad-status function with one that reads XInput first, falling back to real DirectInput enumeration only for (older) controllers with no XInput interface at all, writing the result into the exact struct the game's own untouched button/D-pad code already reads from.

This is also where background input comes from. FF8 natively acquires its controller with DirectInput's `DISCL_FOREGROUND` cooperative level, which only lets the game read the device while its window has focus. XInput has no equivalent concept at all - `XInputGetState()` returns a controller's real state to any process, focused or not, always. Once a controller is going through XInput instead of DirectInput, focus-gating is simply gone; there's no separate flag governing it one way or the other.

### DirectInput probing and freezing

If no XInput controller is connected, these DLLs fall back to probing for a DirectInput controller, but the DirectInput setup (device enumeration, cooperative-level negotiation, etc.) takes CPU cycles, and originally it would retry every frame, causing a large amount of game lag and stuttering if no XInput controller is detected.

To fight this, **retries are capped to once a second for the first 15 seconds after game launch, then giving up for the rest of the session.** Tunable via `kRetryIntervalMs`/`kGiveUpAfterMs` in `src/joystick.cpp`.

## License

GPLv3 — see `LICENSE.TXT`. Derivative work of [FFNx](https://github.com/julianxhokaxhiu/FFNx).
