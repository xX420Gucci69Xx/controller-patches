/****************************************************************************/
// FF8 Analog Movement Patch
//
// Installs FFNx's PR #632 "360 degree analog movement" patch for FF8, plus
// the DirectInput/XInput gamepad-status bridge it turned out to depend on.
/****************************************************************************/
#pragma once

#include "externals.h"

// Resolves externals and installs all hooks. Returns false (having logged
// why) if this isn't a recognized FF8 1.2 build.
bool install_analog_hooks();
