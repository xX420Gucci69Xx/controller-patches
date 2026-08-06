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

struct Ff8Externals
{
	uint32_t start;                             // hardcoded per detected build
	uint32_t winmain;
	uint32_t main_entry;
	uint32_t pubintro_init;
	uint32_t pubintro_main_loop;
	uint32_t credits_main_loop;
	uint32_t go_to_main_menu_main_loop;
	uint32_t main_menu_main_loop;
	uint32_t sub_470630;
	uint32_t main_loop;
	uint32_t field_main_loop;
	uint32_t worldmap_main_loop;
	uint32_t sub_471f70;
	uint32_t sub_4767b0;
	uint32_t sub_4789a0;                        // field input handler
	uint32_t worldmap_with_fog_sub_53fac0;
	uint32_t worldmap_input_update_sub_559240;  // world map input handler

	// DirectInput gamepad status bridge chain
	uint32_t sub_467c00;
	uint32_t sub_468810;
	uint32_t dinput_init_gamepad;
	uint32_t engine_eval_process_input;
	uint32_t engine_eval_keyboard_gamepad_input;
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
