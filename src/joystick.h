/****************************************************************************/
// FF8 Analog Movement Patch
//
// Ported near-verbatim from FFNx's src/joystick.h (a DirectInput8 wrapper,
// itself inspired by https://bell0bytes.eu/directinput/). Covers controllers
// that never expose an XInput interface (older wheels/joysticks/fightsticks,
// some PS-style pads) - this is the fallback path when
// Gamepad::CheckConnection() (XInput) finds nothing.
//
// Unlike FFNx's version, this one does NOT WMI-check enumerated devices to
// skip ones that are secretly also XInput-capable: that check is only ever
// reached here after Gamepad::CheckConnection() already found zero live
// XInput devices, so nothing DirectInput enumerates can be one. The WMI
// query is also slow (real, measured freeze - see hooks.cpp callers), so
// it's dropped rather than throttled.
/****************************************************************************/
#pragma once

#ifndef DIRECTINPUT_VERSION
#define DIRECTINPUT_VERSION 0x0800
#endif
#include <dinput.h>

class Joystick
{
private:
	LPDIRECTINPUT8 dev = nullptr;
	LPDIRECTINPUTDEVICE8 gameController = nullptr;
	DIJOYSTATE2 currentState{};

	// Transient handoff from enumerateGameControllers to CheckConnection -
	// first device EnumDevices finds becomes the candidate (nothing here
	// ever chose among several, so no need to collect a list of them).
	LPDIRECTINPUTDEVICE8 enumeratedController = nullptr;
	BOOL enumerateGameControllers(LPCDIDEVICEINSTANCE devInst);

	static BOOL CALLBACK staticEnumerateGameControllers(LPCDIDEVICEINSTANCE devInst, LPVOID pvRef);
	static BOOL CALLBACK staticSetGameControllerProperties(LPCDIDEVICEOBJECTINSTANCE devObjInst, LPVOID pvRef);

public:
	LPDIJOYSTATE2 GetState() { return &currentState; }
	bool CheckConnection();
	bool Refresh();
	void Clean();

	LONG GetDeadZone(float percent);
};

extern Joystick joystick;
