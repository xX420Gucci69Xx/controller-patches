/****************************************************************************/
// FF8 Analog Movement Patch - see externals.h for provenance/verification.
/****************************************************************************/
#include "externals.h"
#include "patch.h"
#include "log.h"

#include <cstdint>

namespace
{
	inline uint32_t va_u32(uint32_t va)
	{
		return *(volatile uint32_t *)va;
	}

	// Mirrors FFNx's get_version() (src/common.cpp): a handful of fixed
	// bytes near the exe's own entry point differ per localized 1.2 build.
	// Only the values relevant to FF8 1.2 builds are kept here.
	enum Ff8Version
	{
		VERSION_UNKNOWN = 0,
		VERSION_FF8_12_US,
		VERSION_FF8_12_US_NV,
		VERSION_FF8_12_FR,
		VERSION_FF8_12_FR_NV,
		VERSION_FF8_12_DE,
		VERSION_FF8_12_DE_NV,
		VERSION_FF8_12_SP,
		VERSION_FF8_12_SP_NV,
		VERSION_FF8_12_IT,
		VERSION_FF8_12_IT_NV,
		VERSION_FF8_12_US_EIDOS,
		VERSION_FF8_12_US_EIDOS_NV,
		VERSION_FF8_12_JP,
		VERSION_FF8_12_JP_NV,
	};

	Ff8Version detect_version()
	{
		uint32_t check1 = va_u32(0x401004);
		uint32_t check2 = va_u32(0x401404);

		if (check1 == 0x3885048D && check2 == 0x159618) return VERSION_FF8_12_US;
		if (check1 == 0x3885048D && check2 == 0x1597C8) return VERSION_FF8_12_US_NV;
		if (check1 == 0x1085048D && check2 == 0x159B48) return VERSION_FF8_12_FR;
		if (check1 == 0x1085048D && check2 == 0x159CF8) return VERSION_FF8_12_FR_NV;
		if (check1 == 0xA885048D && check2 == 0x159C48) return VERSION_FF8_12_DE;
		if (check1 == 0xA885048D && check2 == 0x159DF8) return VERSION_FF8_12_DE_NV;
		if (check1 == 0x8085048D && check2 == 0x159C38) return VERSION_FF8_12_SP;
		if (check1 == 0x8085048D && check2 == 0x159DE8) return VERSION_FF8_12_SP_NV;
		if (check1 == 0xB885048D && check2 == 0x159BC8) return VERSION_FF8_12_IT;
		if (check1 == 0xB885048D && check2 == 0x159D78) return VERSION_FF8_12_IT_NV;
		if (check1 == 0x2885048D && check2 == 0x159598) return VERSION_FF8_12_US_EIDOS;
		if (check1 == 0x2885048D && check2 == 0x159748) return VERSION_FF8_12_US_EIDOS_NV;
		if (check1 == 0x1B6E9CC && check2 == 0x7C8DFFC9)
		{
			return (va_u32(0x401010) == 0x24AC) ? VERSION_FF8_12_JP_NV : VERSION_FF8_12_JP;
		}

		log_warn("unrecognized build (check1=%#x check2=%#x) - not a known FF8 1.2 exe, no hooks installed\n", check1, check2);
		return VERSION_UNKNOWN;
	}

	uint32_t start_address_for(Ff8Version v)
	{
		switch (v)
		{
		case VERSION_FF8_12_US:            return 0x55AC07;
		case VERSION_FF8_12_US_NV:         return 0x55ADB7;
		case VERSION_FF8_12_FR:            return 0x55B137;
		case VERSION_FF8_12_FR_NV:         return 0x55B2E7;
		case VERSION_FF8_12_DE:            return 0x55B237;
		case VERSION_FF8_12_DE_NV:         return 0x55B3E7;
		case VERSION_FF8_12_SP:            return 0x55B227;
		case VERSION_FF8_12_SP_NV:         return 0x55B3D7;
		case VERSION_FF8_12_IT:            return 0x55B1B7;
		case VERSION_FF8_12_IT_NV:         return 0x55B367;
		case VERSION_FF8_12_US_EIDOS:      return 0x55AB87;
		case VERSION_FF8_12_US_EIDOS_NV:   return 0x55AD37;
		case VERSION_FF8_12_JP:            return 0x55F487;
		case VERSION_FF8_12_JP_NV:         return 0x55F6E7;
		default:                           return 0;
		}
	}
}

bool ff8_resolve_externals(Ff8Externals &out)
{
	Ff8Version version = detect_version();
	if (version == VERSION_UNKNOWN)
	{
		return false;
	}

	out.is_jp_version = (version == VERSION_FF8_12_JP || version == VERSION_FF8_12_JP_NV);
	out.is_us_version = (version == VERSION_FF8_12_US || version == VERSION_FF8_12_US_NV ||
		version == VERSION_FF8_12_US_EIDOS || version == VERSION_FF8_12_US_EIDOS_NV);

	uint32_t start = start_address_for(version);
	log_info("detected FF8 1.2 build, start=%#x (jp=%d us=%d)\n", start, out.is_jp_version, out.is_us_version);

	// This chain is a direct, trimmed port of ff8_find_externals() in
	// FFNx's ff8_data.cpp - see externals.h for the verification note.
	uint32_t winmain = get_relative_call(start, 0xDB);
	uint32_t main_entry = get_relative_call(winmain, 0x4D);
	if (out.is_jp_version)
	{
		main_entry = get_relative_call(main_entry, 0x0);
	}

	uint32_t pubintro_init = get_absolute_value(main_entry, 0x158);
	if (out.is_jp_version)
	{
		pubintro_init = get_relative_call(pubintro_init, 0x0);
	}

	uint32_t pubintro_main_loop = get_absolute_value(main_entry, 0x180);
	uint32_t credits_main_loop = get_absolute_value(pubintro_main_loop, 0x6D);
	uint32_t go_to_main_menu_main_loop = get_absolute_value(credits_main_loop, 0xE2);
	uint32_t main_menu_main_loop = get_absolute_value(go_to_main_menu_main_loop, 0x2B);
	uint32_t sub_470630 = get_absolute_value(main_menu_main_loop, 0xE4);
	uint32_t main_loop = get_absolute_value(sub_470630, 0x24);

	uint32_t field_main_loop, worldmap_main_loop;
	if (out.is_jp_version)
	{
		field_main_loop = get_absolute_value(main_loop, 0x144 + 3);
		worldmap_main_loop = get_absolute_value(main_loop, 0x2D0 + 4);
	}
	else
	{
		field_main_loop = get_absolute_value(main_loop, 0x144);
		worldmap_main_loop = get_absolute_value(main_loop, 0x2D0);
	}

	uint32_t sub_471f70 = get_relative_call(field_main_loop, 0x148);

	uint32_t sub_4767b0;
	if (out.is_jp_version)
	{
		sub_4767b0 = get_relative_call(sub_471f70, 0x4FE - 2);
		out.sub_4789a0 = get_relative_call(sub_4767b0, 0x40F + 3);
	}
	else
	{
		sub_4767b0 = get_relative_call(sub_471f70, 0x4FE);
		out.sub_4789a0 = get_relative_call(sub_4767b0, 0x40F);
	}

	uint32_t worldmap_with_fog_sub_53fac0;
	if (out.is_us_version)
	{
		worldmap_with_fog_sub_53fac0 = get_relative_call(worldmap_main_loop, 0x134);
		out.worldmap_input_update_sub_559240 = get_relative_call(worldmap_with_fog_sub_53fac0, 0x1E);
	}
	else
	{
		worldmap_with_fog_sub_53fac0 = get_relative_call(worldmap_main_loop, 0x137);
		out.worldmap_input_update_sub_559240 = get_relative_call(worldmap_with_fog_sub_53fac0, 0x1C);
	}

	log_info("sub_4789a0=%#x worldmap_input_update_sub_559240=%#x\n", out.sub_4789a0, out.worldmap_input_update_sub_559240);

	// DirectInput gamepad status bridge chain - ported from FFNx's
	// ff8_find_externals(); resolves the two functions to fully replace
	// (dinput_init_gamepad/dinput_update_gamepad_status) and the DIJOYSTATE2
	// struct they populate, which the game's own digital button/D-pad code
	// reads from untouched.
	uint32_t sub_467c00 = get_relative_call(pubintro_init, 0xB5);
	uint32_t sub_468810 = get_relative_call(sub_467c00, 0x59);
	out.dinput_init_gamepad = get_relative_call(sub_468810, 0xB4);

	uint32_t engine_eval_process_input = get_relative_call(pubintro_main_loop, 0x4);
	uint32_t engine_eval_keyboard_gamepad_input = get_relative_call(engine_eval_process_input, 0x16);
	out.dinput_update_gamepad_status = get_relative_call(engine_eval_keyboard_gamepad_input, 0x1B);
	out.dinput_gamepad_state = (LPDIJOYSTATE2)get_absolute_value(out.dinput_update_gamepad_status, 0x1B);

	log_info("dinput_init_gamepad=%#x dinput_update_gamepad_status=%#x dinput_gamepad_state=%#x\n",
		out.dinput_init_gamepad, out.dinput_update_gamepad_status, (uint32_t)out.dinput_gamepad_state);

	return true;
}
