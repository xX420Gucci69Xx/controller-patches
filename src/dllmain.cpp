/****************************************************************************/
// FF8 Analog Movement Patch
//
// This DLL is installed as FF8's AF3DN.P (see README.md). It does not
// reimplement any of AF3DN.P's real behavior: every one of its real
// exports is forwarded straight through to the renamed original DLL via
// linker /export pragmas (exports.cpp) - see README.md for the install
// steps. The only code here is the hook installer, run once when the
// process attaches to this DLL.
/****************************************************************************/
#include <windows.h>
#include "hooks.h"
#include "log.h"

BOOL WINAPI DllMain(HINSTANCE /*hinstDLL*/, DWORD fdwReason, LPVOID /*lpvReserved*/)
{
	if (fdwReason == DLL_PROCESS_ATTACH)
	{
		log_init();
#ifdef FF8_MOD_ANALOG_MOVEMENT
		log_info("ff8_analog_movement loaded\n");
#else
		log_info("ff8_background_input loaded\n");
#endif
		install_hooks();
	}

	return TRUE;
}
