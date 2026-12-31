/****************************************************************************/
// FF8 Analog Movement Patch
/****************************************************************************/
#include "gamepad.h"

#include <cmath>

Gamepad gamepad;

bool Gamepad::CheckConnection()
{
	int controllerId = -1;

	for (DWORD i = 0; i < XUSER_MAX_COUNT && controllerId == -1; i++)
	{
		XINPUT_STATE s{};
		if (XInputGetState(i, &s) == ERROR_SUCCESS)
		{
			controllerId = i;
		}
	}

	cId = controllerId;

	return controllerId != -1;
}

bool Gamepad::Refresh()
{
	if (cId == -1)
	{
		CheckConnection();
	}

	if (cId == -1)
	{
		return false;
	}

	ZeroMemory(&state, sizeof(XINPUT_STATE));
	if (XInputGetState(cId, &state) != ERROR_SUCCESS)
	{
		cId = -1;
		return false;
	}

	float normLX = fmaxf(-1.0f, (float)state.Gamepad.sThumbLX / 32767.0f);
	float normLY = -fmaxf(-1.0f, (float)state.Gamepad.sThumbLY / 32767.0f);

	leftStickX = (fabsf(normLX) < deadzoneX ? 0.0f : (fabsf(normLX) - deadzoneX) * (normLX / fabsf(normLX)));
	leftStickY = (fabsf(normLY) < deadzoneY ? 0.0f : (fabsf(normLY) - deadzoneY) * (normLY / fabsf(normLY)));

	if (deadzoneX > 0) leftStickX *= 1.0f / (1.0f - deadzoneX);
	if (deadzoneY > 0) leftStickY *= 1.0f / (1.0f - deadzoneY);

	float normRX = fmaxf(-1.0f, (float)state.Gamepad.sThumbRX / 32767.0f);
	float normRY = fmaxf(-1.0f, (float)state.Gamepad.sThumbRY / 32767.0f);

	rightStickX = (fabsf(normRX) < deadzoneX ? 0.0f : (fabsf(normRX) - deadzoneX) * (normRX / fabsf(normRX)));
	rightStickY = (fabsf(normRY) < deadzoneY ? 0.0f : (fabsf(normRY) - deadzoneY) * (normRY / fabsf(normRY)));

	if (deadzoneX > 0) rightStickX *= 1.0f / (1.0f - deadzoneX);
	if (deadzoneY > 0) rightStickY *= 1.0f / (1.0f - deadzoneY);

	leftTrigger = (float)state.Gamepad.bLeftTrigger / 255.0f;
	rightTrigger = (float)state.Gamepad.bRightTrigger / 255.0f;

	return true;
}

bool Gamepad::IsPressed(WORD button) const
{
	return (state.Gamepad.wButtons & button) != 0;
}
