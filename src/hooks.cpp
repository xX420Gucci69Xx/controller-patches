/****************************************************************************/
// FF8 Analog Movement Patch
//
// 1. The 7-call-site analog patch (ff8_get_analog_value/_wm below) 
//    redirects a handful of existing analog-axis-read calls inside
//    the field/world-map input handlers so they return real 
//    continuous stick values.
//
// 2. A full replacement of the game's own DirectInput gamepad-status
//    function (ff8_init_gamepad/ff8_update_gamepad_status below), which
//    turned out to be a hard prerequisite. FF8's native input code only 
//    ever reads controllers through DirectInput.
//    Most modern controllers only expose an XInput interface which was
//    invisible to that path with or without #1 above. This replacement
//    add XInput (preferred) and legacy DirectInput (fallback) into the 
//    DIJOYSTATE2 struct the game's own untouched button/D-pad code reads
//    from.
/****************************************************************************/
#include "hooks.h"
#include "patch.h"
#include "gamepad.h"
#include "joystick.h"
#include "log.h"

#include <cstdint>
#include <climits>

namespace
{
	Ff8Externals g_externals{};

	bool g_xinput_connected = false;

#ifdef FF8_MOD_TURBO
	// Frames a turbo button stays in each state before flipping (1 = as
	// fast as the input-poll rate allows: on 1 frame, off 1 frame).
	// Change and rebuild to adjust rate.
	constexpr uint32_t kTurboHalfPeriodFrames = 1;
#endif

	// PSX-analog-pad-style: 0-255, centered at 0x80. Same deadzone/clamp
	// math as FFNx's ff8_update_gamepad_status.
	int g_left_stick_x = 0x80;
	int g_left_stick_y = 0x80;
	int g_right_stick_x = 0x80;
	int g_right_stick_y = 0x80;

#ifdef FF8_MOD_ANALOG_MOVEMENT
	int ff8_get_analog_value(int8_t /*port*/, int type, int8_t /*offset*/)
	{
		switch (type)
		{
		case 0: return g_right_stick_x;
		case 1: return g_right_stick_y;
		case 2: return g_left_stick_x;
		case 3: return g_left_stick_y;
		default: return -1;
		}
	}

	// World map variant: additionally clears the D-pad key bits the engine
	// independently derives from the same stick, so they don't fight the
	// real analog value once the stick is off-center.
	int ff8_get_analog_value_wm(int8_t port, int type, int8_t offset)
	{
		if (g_left_stick_x != 0x80 || g_left_stick_y != 0x80)
		{
			uint32_t keyscan_ptr_slot = g_externals.worldmap_input_update_sub_559240 + (g_externals.is_us_version ? 0x64 : 0x61);
			uint32_t index_slot = g_externals.worldmap_input_update_sub_559240 + (g_externals.is_us_version ? 0x9 : 0x6);

			int *keyscans = *(int **)keyscan_ptr_slot;
			int index = **(int **)index_slot;

			keyscans[index] &= 0x0FFF; // clear D-pad key bits
		}

		return ff8_get_analog_value(port, type, offset);
	}
#endif

	int ff8_init_gamepad()
	{
		if (gamepad.CheckConnection())
		{
			return TRUE;
		}

		if (joystick.Refresh())
		{
			return TRUE;
		}

		return FALSE;
	}

	// This build's exact FF8_EN.exe was confirmed to identify itself to
	// FF8_Launcher.exe as the standard Square Enix Steam stock launcher
	// (see FFNx's own steam_stock_launcher detection) - fixed true here
	// since it's this project's one confirmed target. Only affects which
  // XInput face button reads as which PSX button (A/Cross vs. B/Circle).
	constexpr bool kSteamStockLauncher = true;

	LPDIJOYSTATE2 ff8_update_gamepad_status()
	{
		LPDIJOYSTATE2 state = g_externals.dinput_gamepad_state;

		state->rgdwPOV[0] = (DWORD)-1;
		state->lX = 0;
		state->lY = 0;
		state->lRx = 0;
		state->lRy = 0;

		if (!g_xinput_connected && gamepad.CheckConnection())
		{
			log_info("XInput controller connected\n");
			g_xinput_connected = true;
			joystick.Clean();
		}
		else if (g_xinput_connected && !gamepad.CheckConnection())
		{
			log_info("XInput controller disconnected\n");
			g_xinput_connected = false;
		}

		int lX = 0, lY = 0, rX = 0, rY = 0;

		if (g_xinput_connected)
		{
			if (!gamepad.Refresh())
			{
				return state;
			}

		if (gamepad.leftStickY < 0.5f || gamepad.IsPressed(XINPUT_GAMEPAD_DPAD_UP))
			{
    			state->lY = (LONG)0xFFFFFFFF;
    			state->rgdwPOV[0] = 0;
			}
		else if (gamepad.leftStickY > -0.5f || gamepad.IsPressed(XINPUT_GAMEPAD_DPAD_DOWN))
			{
    			state->lY = -(LONG)0xFFFFFFFF;
    			state->rgdwPOV[0] = 18000;
			}

			if (gamepad.leftStickX < -0.5f || gamepad.IsPressed(XINPUT_GAMEPAD_DPAD_LEFT))
			{
				state->lX = (LONG)0xFFFFFFFF;
				state->rgdwPOV[0] = 27000;
			}
			else if (gamepad.leftStickX > 0.5f || gamepad.IsPressed(XINPUT_GAMEPAD_DPAD_RIGHT))
			{
				state->lX = -(LONG)0xFFFFFFFF;
				state->rgdwPOV[0] = 9000;
			}

			lY = int(gamepad.leftStickY * 0x80);
			lX = int(gamepad.leftStickX * 0x80);
			rY = int(gamepad.rightStickY * 0x80);
			rX = int(gamepad.rightStickX * 0x80);

			if (gamepad.rightStickY > 0.5f) state->lRy = (LONG)0xFFFFFFFF;
			else if (gamepad.rightStickY < -0.5f) state->lRy = -(LONG)0xFFFFFFFF;

			if (gamepad.rightStickX > 0.5f) state->lRx = -(LONG)0xFFFFFFFF;
			else if (gamepad.rightStickX < -0.5f) state->lRx = (LONG)0xFFFFFFFF;

			state->lZ = 0;
			state->lRz = 0;
			state->rglSlider[0] = 0;
			state->rglSlider[1] = 0;
			state->rgdwPOV[1] = (DWORD)-1;
			state->rgdwPOV[2] = (DWORD)-1;
			state->rgdwPOV[3] = (DWORD)-1;
			state->rgbButtons[0] = gamepad.IsPressed(kSteamStockLauncher ? XINPUT_GAMEPAD_A : XINPUT_GAMEPAD_X) ? 0x80 : 0;
			state->rgbButtons[1] = gamepad.IsPressed(kSteamStockLauncher ? XINPUT_GAMEPAD_B : XINPUT_GAMEPAD_A) ? 0x80 : 0;
			state->rgbButtons[2] = gamepad.IsPressed(kSteamStockLauncher ? XINPUT_GAMEPAD_X : XINPUT_GAMEPAD_B) ? 0x80 : 0;
			state->rgbButtons[3] = gamepad.IsPressed(XINPUT_GAMEPAD_Y) ? 0x80 : 0;
			state->rgbButtons[4] = gamepad.IsPressed(XINPUT_GAMEPAD_LEFT_SHOULDER) ? 0x80 : 0;
			state->rgbButtons[5] = gamepad.IsPressed(XINPUT_GAMEPAD_RIGHT_SHOULDER) ? 0x80 : 0;
			state->rgbButtons[6] = (kSteamStockLauncher ? gamepad.leftTrigger > 0.85f : gamepad.IsPressed(XINPUT_GAMEPAD_BACK)) ? 0x80 : 0;
			state->rgbButtons[7] = (kSteamStockLauncher ? gamepad.rightTrigger > 0.85f : gamepad.IsPressed(XINPUT_GAMEPAD_START)) ? 0x80 : 0;
			state->rgbButtons[8] = (kSteamStockLauncher ? gamepad.IsPressed(XINPUT_GAMEPAD_BACK) : gamepad.leftTrigger > 0.85f) ? 0x80 : 0;
			state->rgbButtons[9] = (kSteamStockLauncher ? gamepad.IsPressed(XINPUT_GAMEPAD_START) : gamepad.rightTrigger > 0.85f) ? 0x80 : 0;
			state->rgbButtons[10] = gamepad.IsPressed(XINPUT_GAMEPAD_LEFT_THUMB) ? 0x80 : 0;
			state->rgbButtons[11] = gamepad.IsPressed(XINPUT_GAMEPAD_RIGHT_THUMB) ? 0x80 : 0;
			state->rgbButtons[12] = gamepad.IsPressed(0x400) ? 0x80 : 0; // Guide/PS button
		}
		else
		{
			if (!joystick.Refresh())
			{
				return state;
			}

			LPDIJOYSTATE2 js = joystick.GetState();

			if (js->lY < joystick.GetDeadZone(-0.5f) || js->rgdwPOV[0] == 0)
			{
				state->lY = (LONG)0xFFFFFFFF;
				state->rgdwPOV[0] = 0;
			}
			else if (js->lY > joystick.GetDeadZone(0.5f) || js->rgdwPOV[0] == 18000)
			{
				state->lY = -(LONG)0xFFFFFFFF;
				state->rgdwPOV[0] = 18000;
			}

			if (js->lX < joystick.GetDeadZone(-0.5f) || js->rgdwPOV[0] == 27000)
			{
				state->lX = (LONG)0xFFFFFFFF;
				state->rgdwPOV[0] = 27000;
			}
			else if (js->lX > joystick.GetDeadZone(0.5f) || js->rgdwPOV[0] == 9000)
			{
				state->lX = -(LONG)0xFFFFFFFF;
				state->rgdwPOV[0] = 9000;
			}

			lY = -int(js->lY * 0x80 / SHRT_MAX);
			lX = int(js->lX * 0x80 / SHRT_MAX);
			rY = -int(js->lRy * 0x80 / SHRT_MAX);
			rX = int(js->lRx * 0x80 / SHRT_MAX);

			if (js->lRy < joystick.GetDeadZone(-0.5f)) state->lRy = (LONG)0xFFFFFFFF;
			else if (js->lRy > joystick.GetDeadZone(0.5f)) state->lRy = -(LONG)0xFFFFFFFF;

			if (js->lRx > joystick.GetDeadZone(0.5f)) state->lRx = -(LONG)0xFFFFFFFF;
			else if (js->lRx < joystick.GetDeadZone(-0.5f)) state->lRx = (LONG)0xFFFFFFFF;

			state->lZ = 0;
			state->lRz = 0;
			state->rglSlider[0] = 0;
			state->rglSlider[1] = 0;
			state->rgdwPOV[1] = (DWORD)-1;
			state->rgdwPOV[2] = (DWORD)-1;
			state->rgdwPOV[3] = (DWORD)-1;
			for (int i = 0; i < 13; i++)
			{
				state->rgbButtons[i] = js->rgbButtons[i] & 0x80 ? 0x80 : 0;
			}
		}

#ifdef FF8_MOD_TURBO
		// rgbButtons[0..3] are the 4 face buttons (Cross/Circle/Square/
		// Triangle) in both branches above. 50% duty cycle; same rate for
		// all 4, no per-button rate yet - see kTurboHalfPeriodFrames.
		static uint32_t turbo_frame = 0;
		if ((turbo_frame++ / kTurboHalfPeriodFrames) & 1)
		{
			for (int i = 0; i < 4; i++) state->rgbButtons[i] = 0;
		}
#endif

		g_left_stick_y = -lY + 0x80;
		if (g_left_stick_y > 255) g_left_stick_y = 255;
		if (g_left_stick_y < 0) g_left_stick_y = 0;

		g_left_stick_x = lX + 0x80;
		if (g_left_stick_x > 255) g_left_stick_x = 255;
		if (g_left_stick_x < 0) g_left_stick_x = 0;

		int mul = (g_left_stick_x - 128) * (g_left_stick_x - 128) + (g_left_stick_y - 128) * (g_left_stick_y - 128);
		if (mul < 1600)
		{
			g_left_stick_y = 0x80;
			g_left_stick_x = 0x80;
		}

		g_right_stick_y = -rY + 0x80;
		if (g_right_stick_y > 255) g_right_stick_y = 255;
		if (g_right_stick_y < 0) g_right_stick_y = 0;

		g_right_stick_x = rX + 0x80;
		if (g_right_stick_x > 255) g_right_stick_x = 255;
		if (g_right_stick_x < 0) g_right_stick_x = 0;

		mul = (g_right_stick_x - 128) * (g_right_stick_x - 128) + (g_right_stick_y - 128) * (g_right_stick_y - 128);
		if (mul < 1600)
		{
			g_right_stick_y = 0x80;
			g_right_stick_x = 0x80;
		}

		return state;
	}

	// DirectInput bridge: full replacement, not a call-site redirect - the
	// game's own broken/incompatible-with-XInput-only-pads implementations
	// are entirely superseded after this. This is the one piece both DLL
	// variants always install - see hooks.h.
	void install_gamepad_bridge()
	{
		replace_function(g_externals.dinput_init_gamepad, (void *)ff8_init_gamepad);
		replace_function(g_externals.dinput_update_gamepad_status, (void *)ff8_update_gamepad_status);
	}

#ifdef FF8_MOD_ANALOG_MOVEMENT
	// The 7-call-site analog patch - only installed in the
	// ff8_analog_movement variant. See hooks.h.
	void install_analog_movement_hooks()
	{
		// Field: 3 call sites at fixed offsets into sub_4789a0, non-JP builds
		// use +0x336/+0x347/+0x35B, JP builds use +0x320/+0x331/+0x345.
		uint32_t field_test_off = g_externals.is_jp_version ? 0x320 : 0x336;
		uint32_t field_lx_off = g_externals.is_jp_version ? 0x331 : 0x347;
		uint32_t field_ly_off = g_externals.is_jp_version ? 0x345 : 0x35B;

		replace_call(g_externals.sub_4789a0 + field_test_off, (void *)ff8_get_analog_value);
		replace_call(g_externals.sub_4789a0 + field_lx_off, (void *)ff8_get_analog_value);
		replace_call(g_externals.sub_4789a0 + field_ly_off, (void *)ff8_get_analog_value);

		// World map: 4 call sites at fixed offsets into
		// worldmap_input_update_sub_559240, US builds use +0xC2/+0xD2/+0xE2/+0xF2,
		// other localizations use +0xBF/+0xCF/+0xDF/+0xEF.
		uint32_t wm_lx_off = g_externals.is_us_version ? 0xC2 : 0xBF;
		uint32_t wm_ly_off = g_externals.is_us_version ? 0xD2 : 0xCF;
		uint32_t wm_rx_off = g_externals.is_us_version ? 0xE2 : 0xDF;
		uint32_t wm_ry_off = g_externals.is_us_version ? 0xF2 : 0xEF;

		replace_call(g_externals.worldmap_input_update_sub_559240 + wm_lx_off, (void *)ff8_get_analog_value_wm);
		replace_call(g_externals.worldmap_input_update_sub_559240 + wm_ly_off, (void *)ff8_get_analog_value);
		replace_call(g_externals.worldmap_input_update_sub_559240 + wm_rx_off, (void *)ff8_get_analog_value);
		replace_call(g_externals.worldmap_input_update_sub_559240 + wm_ry_off, (void *)ff8_get_analog_value);
	}
#endif
}

bool install_hooks()
{
	if (!ff8_resolve_externals(g_externals))
	{
		return false;
	}

	install_gamepad_bridge();
	log_info("CUSTOM BUILD: LEFT STICK Y INVERTED\n");

#ifdef FF8_MOD_ANALOG_MOVEMENT
	install_analog_movement_hooks();
	log_info("DirectInput/XInput bridge + analog movement hooks installed\n");
#else
	log_info("DirectInput/XInput bridge installed (background input; no analog movement hooks in this variant)\n");
#endif

	return true;
}
