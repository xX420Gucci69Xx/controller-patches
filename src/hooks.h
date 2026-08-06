/****************************************************************************/
// FF8 Analog Movement Patch
//
// This source tree builds two independent DLL variants (see CMakeLists.txt):
//
// - ff8_analog_movement: the full patch - the DirectInput/XInput gamepad
//   bridge below, PLUS FFNx's PR #632 "360 degree analog movement" hooks.
// - ff8_background_input: just the bridge, with the analog-movement hooks
//   left uninstalled. The bridge's defining side effect - the game accepts
//   controller input while its window doesn't have focus, since XInput
//   (unlike the DirectInput cooperative levels FF8 natively uses) has no
//   concept of focus-gated device acquisition at all - is what this variant
//   is actually for. See hooks.cpp's header comment for why the bridge
//   exists in the first place.
//
// Which hooks install_hooks() installs is controlled by the
// FF8_MOD_ANALOG_MOVEMENT compile definition, set per CMake target.
/****************************************************************************/
#pragma once

#include "externals.h"

// Resolves externals and installs this variant's hooks. Returns false
// (having logged why) if this isn't a recognized FF8 1.2 build.
bool install_hooks();
