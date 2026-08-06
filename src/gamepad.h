/****************************************************************************/
// FF8 Analog Movement Patch
//
// Ported from FFNx's src/gamepad.h (thin XInput wrapper)
/****************************************************************************/
#pragma once

#include <windows.h>
#include <xinput.h>

// Kudos to https://katyscode.wordpress.com/2013/08/30/xinput-tutorial-part-1-adding-gamepad-support-to-your-windows-game/
class Gamepad
{
private:
	int cId = -1;
	XINPUT_STATE state{};

	float deadzoneX;
	float deadzoneY;

public:
	Gamepad() : deadzoneX(0.05f), deadzoneY(0.02f) {}

	float leftStickX = 0;
	float leftStickY = 0;
	float rightStickX = 0;
	float rightStickY = 0;
	float leftTrigger = 0;
	float rightTrigger = 0;

	XINPUT_GAMEPAD *GetState() { return &state.Gamepad; }
	bool CheckConnection();
	bool Refresh();
	bool IsPressed(WORD button) const;
};

extern Gamepad gamepad;
