/****************************************************************************/
// FF8 Analog Movement Patch
/****************************************************************************/
#include "joystick.h"
#include "log.h"

#ifndef SAFE_RELEASE
#define SAFE_RELEASE(p) { if(p) { (p)->Release(); (p)=NULL; } }
#endif

Joystick joystick;

namespace
{
	// FFNx resolves the game's HWND/HINSTANCE from its own window-creation
	// hook; this project doesn't have one, so find them the direct way -
	// this process's own module handle, and its first visible top-level
	// window (by the time a controller is actually polled, the game's main
	// window already exists).
	struct FindWindowState
	{
		DWORD pid;
		HWND result = nullptr;
	};

	BOOL CALLBACK find_window_proc(HWND hwnd, LPARAM lparam)
	{
		FindWindowState *s = (FindWindowState *)lparam;
		DWORD pid = 0;
		GetWindowThreadProcessId(hwnd, &pid);
		if (pid == s->pid && IsWindowVisible(hwnd))
		{
			s->result = hwnd;
			return FALSE;
		}
		return TRUE;
	}

	HWND find_game_window()
	{
		FindWindowState s{GetCurrentProcessId()};
		EnumWindows(find_window_proc, (LPARAM)&s);
		return s.result;
	}
}

BOOL CALLBACK Joystick::staticEnumerateGameControllers(LPCDIDEVICEINSTANCE devInst, LPVOID pvRef)
{
	return ((Joystick *)pvRef)->enumerateGameControllers(devInst);
}

BOOL CALLBACK Joystick::staticSetGameControllerProperties(LPCDIDEVICEOBJECTINSTANCE devObjInst, LPVOID pvRef)
{
	LPDIRECTINPUTDEVICE8 gameController = (LPDIRECTINPUTDEVICE8)pvRef;
	gameController->Unacquire();

	DIPROPRANGE range{};
	range.lMin = SHRT_MIN;
	range.lMax = SHRT_MAX;
	range.diph.dwSize = sizeof(DIPROPRANGE);
	range.diph.dwHeaderSize = sizeof(DIPROPHEADER);
	range.diph.dwHow = DIPH_BYID;
	range.diph.dwObj = devObjInst->dwType;

	if (FAILED(gameController->SetProperty(DIPROP_RANGE, &range.diph)))
	{
		return DIENUM_STOP;
	}

	return DIENUM_CONTINUE;
}

BOOL Joystick::enumerateGameControllers(LPCDIDEVICEINSTANCE devInst)
{
	if (FAILED(dev->CreateDevice(devInst->guidInstance, &enumeratedController, NULL)))
	{
		return DIENUM_CONTINUE; // try the next device
	}

	log_info("found DirectInput gamepad: %ls\n", devInst->tszInstanceName);
	return DIENUM_STOP; // take the first one that creates successfully
}

bool Joystick::CheckConnection()
{
	if (dev == nullptr)
	{
		// This whole block (DirectInput8Create + EnumDevices + per-device
		// setup) is real, measurable cost, and every failure path below
		// calls Clean(), which nulls `dev` again - so without a throttle,
		// "no DirectInput controller connected" (the normal case whenever
		// no XInput pad is present either) would re-run all of this on
		// every single input-poll frame forever. Retry at most once a
		// second, and only for the first 15 seconds after this DLL loads -
		// if nothing shows up by then it's not coming, so stop paying that
		// cost forever for e.g. a keyboard-only run.
		constexpr DWORD kRetryIntervalMs = 1000;
		constexpr DWORD kGiveUpAfterMs = 15000;

		static DWORD firstAttemptTick = GetTickCount();
		static DWORD nextAttemptTick = 0;
		DWORD nowTick = GetTickCount();

		if (nowTick - firstAttemptTick > kGiveUpAfterMs)
		{
			return false;
		}
		if (nowTick < nextAttemptTick)
		{
			return false;
		}
		nextAttemptTick = nowTick + kRetryIntervalMs;

		// Everything below is fallible (most commonly: find_game_window()
		// returning null because this runs before the game's window
		// exists yet). Only commit to `dev`/`gameController` once every
		// step has actually succeeded - otherwise this object would be
		// left in a half-configured state (device found, but never
		// SetDataFormat/SetCooperativeLevel'd) that looks "connected" to
		// every future call while actually never working, since nothing
		// here retries once dev != nullptr.
		LPDIRECTINPUT8 newDev = nullptr;
		if (FAILED(DirectInput8Create(GetModuleHandle(nullptr), DIRECTINPUT_VERSION, IID_IDirectInput8, (void **)&newDev, nullptr)))
		{
			return false;
		}

		dev = newDev;

		if (FAILED(dev->EnumDevices(DI8DEVCLASS_GAMECTRL, &staticEnumerateGameControllers, this, DIEDFL_ATTACHEDONLY)))
		{
			Clean();
			return false;
		}

		if (!enumeratedController)
		{
			Clean();
			return false;
		}

		LPDIRECTINPUTDEVICE8 candidate = enumeratedController;

		HWND hwnd = find_game_window();
		if (!hwnd)
		{
			Clean();
			return false;
		}

		if (FAILED(candidate->SetCooperativeLevel(hwnd, DISCL_FOREGROUND | DISCL_NONEXCLUSIVE)))
		{
			Clean();
			return false;
		}

		if (FAILED(candidate->SetDataFormat(&c_dfDIJoystick2)))
		{
			Clean();
			return false;
		}

		if (FAILED(candidate->EnumObjects(&staticSetGameControllerProperties, candidate, DIDFT_AXIS)))
		{
			Clean();
			return false;
		}

		gameController = candidate;
		enumeratedController = nullptr; // ownership moved to gameController
		log_info("using DirectInput gamepad\n");
	}

	ZeroMemory(&currentState, sizeof(DIJOYSTATE2));

	return gameController != nullptr;
}

bool Joystick::Refresh()
{
	if (!CheckConnection())
	{
		return false;
	}

	HRESULT hr = gameController->Poll();

	if (FAILED(hr))
	{
		hr = gameController->Acquire();
		while (hr == DIERR_INPUTLOST)
		{
			hr = gameController->Acquire();
		}

		if (hr == DIERR_INVALIDPARAM || hr == DIERR_NOTINITIALIZED || hr == DIERR_OTHERAPPHASPRIO)
		{
			return false;
		}
	}

	return SUCCEEDED(gameController->GetDeviceState(sizeof(DIJOYSTATE2), &currentState));
}

void Joystick::Clean()
{
	// enumeratedController and gameController never point at the same live
	// object at once (see the successful-setup path above), so releasing
	// both unconditionally can't double-release.
	SAFE_RELEASE(enumeratedController);
	SAFE_RELEASE(gameController);
	SAFE_RELEASE(dev);
}

LONG Joystick::GetDeadZone(float percent)
{
	return (LONG)(SHRT_MAX * percent);
}
