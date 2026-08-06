/****************************************************************************/
// FF8 Analog Movement Patch
//
// Ported near-verbatim from FFNx's src/joystick.h (a DirectInput8 wrapper,
// itself inspired by https://bell0bytes.eu/directinput/). Covers controllers
// that never expose an XInput interface (older wheels/joysticks/fightsticks, 
// some PS-style pads) - this is the fallback path when 
// Gamepad::CheckConnection() (XInput) finds nothing.
/****************************************************************************/
#pragma once

#include <vector>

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

	std::vector<LPDIRECTINPUTDEVICE8> gameControllers;

	BOOL enumerateGameControllers(LPCDIDEVICEINSTANCE devInst);
	BOOL isXInputDevice(const GUID *pGuidProductFromDirectInput);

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
