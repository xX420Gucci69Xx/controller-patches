/****************************************************************************/
// FF8 Analog Movement Patch
/****************************************************************************/
#include "joystick.h"
#include "log.h"

#include <wbemidl.h>
#include <oleauto.h>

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
	if (isXInputDevice(&devInst->guidProduct))
	{
		return DIENUM_CONTINUE;
	}

	LPDIRECTINPUTDEVICE8 controller;
	if (FAILED(dev->CreateDevice(devInst->guidInstance, &controller, NULL)))
	{
		return DIENUM_CONTINUE;
	}

	log_info("found DirectInput gamepad #%zu: %ls\n", gameControllers.size(), devInst->tszInstanceName);
	gameControllers.push_back(controller);
	return DIENUM_CONTINUE;
}

bool Joystick::CheckConnection()
{
	if (dev == nullptr)
	{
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
		gameControllers.clear();

		if (FAILED(dev->EnumDevices(DI8DEVCLASS_GAMECTRL, &staticEnumerateGameControllers, this, DIEDFL_ATTACHEDONLY)))
		{
			Clean();
			return false;
		}

		if (gameControllers.empty())
		{
			Clean();
			return false;
		}

		LPDIRECTINPUTDEVICE8 candidate = gameControllers.at(0);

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
	for (LPDIRECTINPUTDEVICE8 controller : gameControllers)
	{
		SAFE_RELEASE(controller);
	}

	SAFE_RELEASE(dev);

	dev = nullptr;
	gameController = nullptr;
	gameControllers.clear();
}

LONG Joystick::GetDeadZone(float percent)
{
	return (LONG)(SHRT_MAX * percent);
}

//-----------------------------------------------------------------------------
// Enum each PNP device using WMI and check each device ID to see if it contains
// "IG_" (ex. "VID_045E&PID_028E&IG_00").  If it does, then it's an XInput device
// Unfortunately this information can not be found by just using DirectInput
// (from FFNx, itself adapted from Microsoft's XInput/DirectInput sample)
//-----------------------------------------------------------------------------
BOOL Joystick::isXInputDevice(const GUID *pGuidProductFromDirectInput)
{
	IWbemLocator *pIWbemLocator = NULL;
	IEnumWbemClassObject *pEnumDevices = NULL;
	IWbemClassObject *pDevices[20] = {0};
	IWbemServices *pIWbemServices = NULL;
	BSTR bstrNamespace = NULL;
	BSTR bstrDeviceID = NULL;
	BSTR bstrClassName = NULL;
	DWORD uReturned = 0;
	bool bIsXinputDevice = false;
	UINT iDevice = 0;
	VARIANT var;
	HRESULT hr;

	hr = CoInitialize(NULL);
	bool bCleanupCOM = SUCCEEDED(hr);

	VariantInit(&var);

	hr = CoCreateInstance(__uuidof(WbemLocator), NULL, CLSCTX_INPROC_SERVER, __uuidof(IWbemLocator), (LPVOID *)&pIWbemLocator);
	if (FAILED(hr) || pIWbemLocator == NULL) goto LCleanup;

	bstrNamespace = SysAllocString(L"\\\\.\\root\\cimv2"); if (bstrNamespace == NULL) goto LCleanup;
	bstrClassName = SysAllocString(L"Win32_PNPEntity"); if (bstrClassName == NULL) goto LCleanup;
	bstrDeviceID = SysAllocString(L"DeviceID"); if (bstrDeviceID == NULL) goto LCleanup;

	hr = pIWbemLocator->ConnectServer(bstrNamespace, NULL, NULL, 0L, 0L, NULL, NULL, &pIWbemServices);
	if (FAILED(hr) || pIWbemServices == NULL) goto LCleanup;

	CoSetProxyBlanket(pIWbemServices, RPC_C_AUTHN_WINNT, RPC_C_AUTHZ_NONE, NULL, RPC_C_AUTHN_LEVEL_CALL, RPC_C_IMP_LEVEL_IMPERSONATE, NULL, EOAC_NONE);

	hr = pIWbemServices->CreateInstanceEnum(bstrClassName, 0, NULL, &pEnumDevices);
	if (FAILED(hr) || pEnumDevices == NULL) goto LCleanup;

	for (;;)
	{
		hr = pEnumDevices->Next(10000, 20, pDevices, &uReturned);
		if (FAILED(hr)) goto LCleanup;
		if (uReturned == 0) break;

		for (iDevice = 0; iDevice < uReturned; iDevice++)
		{
			hr = pDevices[iDevice]->Get(bstrDeviceID, 0L, &var, NULL, NULL);
			if (SUCCEEDED(hr) && var.vt == VT_BSTR && var.bstrVal != NULL)
			{
				if (wcsstr(var.bstrVal, L"IG_"))
				{
					DWORD dwPid = 0, dwVid = 0;
					WCHAR *strVid = wcsstr(var.bstrVal, L"VID_");
					if (strVid && swscanf(strVid, L"VID_%4X", &dwVid) != 1) dwVid = 0;
					WCHAR *strPid = wcsstr(var.bstrVal, L"PID_");
					if (strPid && swscanf(strPid, L"PID_%4X", &dwPid) != 1) dwPid = 0;

					DWORD dwVidPid = MAKELONG(dwVid, dwPid);
					if (dwVidPid == pGuidProductFromDirectInput->Data1)
					{
						bIsXinputDevice = true;
						goto LCleanup;
					}
				}
			}
			VariantClear(&var);
			SAFE_RELEASE(pDevices[iDevice]);
		}
	}

LCleanup:
	VariantClear(&var);
	if (bstrNamespace) SysFreeString(bstrNamespace);
	if (bstrDeviceID) SysFreeString(bstrDeviceID);
	if (bstrClassName) SysFreeString(bstrClassName);
	for (iDevice = 0; iDevice < 20; iDevice++) SAFE_RELEASE(pDevices[iDevice]);
	SAFE_RELEASE(pEnumDevices);
	SAFE_RELEASE(pIWbemLocator);
	SAFE_RELEASE(pIWbemServices);

	if (bCleanupCOM) CoUninitialize();

	return bIsXinputDevice;
}
