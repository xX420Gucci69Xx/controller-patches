/****************************************************************************/
// FF8 Analog Movement Patch
//
// Address-resolution chain, ported from FFNx's ff8_data.cpp / common.cpp
/****************************************************************************/
#pragma once

#include <cstdint>

#ifndef DIRECTINPUT_VERSION
#define DIRECTINPUT_VERSION 0x0800
#endif
#include <dinput.h>

// Only what hooks.cpp actually reads after resolution - every intermediate
// hop in the chain (start/winmain/main_entry/... down to these) is a local
// inside ff8_resolve_externals(), not a field here.
struct Ff8Externals
{
	uint32_t sub_4789a0;                        // field input handler
	uint32_t worldmap_input_update_sub_559240;  // world map input handler
	uint32_t dinput_init_gamepad;
	uint32_t dinput_update_gamepad_status;
	LPDIJOYSTATE2 dinput_gamepad_state;

	bool is_jp_version;   // offset chain below sub_4767b0/main_entry differs
	bool is_us_version;   // offset chain for the worldmap branch differs
};

// Reads the fixed version-check bytes FFNx itself uses (0x401004/0x401404,
// and 0x401010 for JP) and resolves the whole externals chain. Returns
// false (logging why) if the running exe doesn't match a known 1.2 build,
// in which case no hooks should be installed.
bool ff8_resolve_externals(Ff8Externals &out);
