/****************************************************************************/
// PARKED / NOT BUILT - abandoned attempt to skip the Steam "Keyboard"
// controls-confirmation screen from inside the mod (focus-free, no keyboard).
// Not in CMakeLists and not called from install_hooks(); kept for reference.
//
// What it does: IAT-hooks PeekMessage on FF8_EN.exe to get a per-frame,
// main-thread callback that fires even while that screen freezes the whole
// title module, then drives the frozen title module + widget from that hook
// to force the confirm without a real focused X.
//
// How far it got: reliably reached the title-menu state (sub 6) focus-free and
// stable-ish, BUT the controls overlay never fully cleared, the menu wasn't
// navigable, and it eventually crashed.
/****************************************************************************/
#include <windows.h>
#include <cstdint>

#include "log.h"

namespace
{
	// US_NV absolute addresses (image base 0x400000, no ASLR on this build).
	constexpr uint32_t OBJ_PTR      = 0x1A79D88;  // *[0x1A79D88] = module-state object
	constexpr uint32_t TITLE_MODULE = 0x004A24B0; // [obj+0xB40] when the title module is active; also the module fn to tick
	constexpr uint32_t SUB_STATE    = 0x01D76C50; // title widget sub_state (4 == controls screen)
	constexpr uint32_t CNT_ADDR     = 0x01D76C86; // title widget fade counter
	constexpr uint32_t TICK_FN_PTR  = 0x00B6932C; // call dword [0xB6932C] -> current frame tick
	constexpr uint32_t OBJ_FRAME_OFF= 0x5C;       // [obj+0x5c] = last-processed frame (internal pacer)
	constexpr uint32_t WIDGET_UPDATE= 0x004E3090; // title widget update fn (ramps/advances its state machine)
	constexpr uint32_t WIDGET_ELEM  = 0x01D76C40; // the title widget element (slot 1)

	typedef int(__cdecl *tick_fn_t)();
	typedef void(__cdecl *module_fn_t)(void *);
	typedef void(__cdecl *widget_fn_t)(void *);

	inline uint8_t *title_module_obj()
	{
		uint8_t *obj = *reinterpret_cast<uint8_t **>(OBJ_PTR);
		if (obj && *reinterpret_cast<uint32_t *>(obj + 0xB40) == TITLE_MODULE)
			return obj;
		return nullptr;
	}

	// ---- IAT hooking -------------------------------------------------------
	typedef BOOL(WINAPI *PeekMessageA_t)(LPMSG, HWND, UINT, UINT, UINT);
	typedef BOOL(WINAPI *PeekMessageW_t)(LPMSG, HWND, UINT, UINT, UINT);
	PeekMessageA_t g_orig_peekA = nullptr;
	PeekMessageW_t g_orig_peekW = nullptr;

	unsigned g_frames = 0;
	bool g_logged_controls = false;

	unsigned g_ticks = 0;

	void on_frame()
	{
		g_frames++;
		uint8_t *obj = title_module_obj();
		if (!obj) return; // only while the title module is the active module

		uint16_t sub = *reinterpret_cast<uint16_t *>(SUB_STATE);

		if (!g_logged_controls)
		{
			log_info("controls-skip: driving title module (frame=%u sub=%d counter=0x%04x)\n",
			         g_frames, (int)sub, (unsigned)*reinterpret_cast<uint16_t *>(CNT_ADDR));
			g_logged_controls = true;
		}

		// Tick the title widget's state machine DIRECTLY -- calling its update
		// fn reliably advances it one step per call (verified), unlike the
		// module's time-gated timestep loop which ticks it only intermittently.
		// At the controls state this ramps the fade counter UP to the confirm
		// threshold (4 -> 5 -> 6) exactly as a real X does.
		(reinterpret_cast<widget_fn_t>(WIDGET_UPDATE))(reinterpret_cast<void *>(WIDGET_ELEM));

		// Once past the confirm (state 6 = title menu), ramp the fade counter
		// back DOWN to 0 so the controls overlay (drawn while counter>0) fades
		// out and the interactive menu beneath is fully revealed.
		if (sub >= 6)
		{
			uint16_t *cnt = reinterpret_cast<uint16_t *>(CNT_ADDR);
			*cnt = (*cnt > 0x199) ? (uint16_t)(*cnt - 0x199) : 0;
		}

		// Drive the module fn too, in the correct main-thread context, so the
		// widget actually RENDERS each frame (its draw runs inside here); the
		// dispatcher won't tick it while the controls screen holds it frozen.
		int tick = (reinterpret_cast<tick_fn_t>(*reinterpret_cast<void **>(TICK_FN_PTR)))();
		*reinterpret_cast<int *>(obj + OBJ_FRAME_OFF) = tick;
		(reinterpret_cast<module_fn_t>(TITLE_MODULE))(obj);
		g_ticks++;

		if ((g_ticks % 60u) == 0u)
			log_info("controls-skip: driven %u ticks, sub=%d counter=0x%04x\n",
			         g_ticks, (int)*reinterpret_cast<uint16_t *>(SUB_STATE),
			         (unsigned)*reinterpret_cast<uint16_t *>(CNT_ADDR));
	}

	BOOL WINAPI hook_peekA(LPMSG m, HWND h, UINT mn, UINT mx, UINT rm)
	{
		BOOL r = g_orig_peekA(m, h, mn, mx, rm);
		on_frame();
		return r;
	}
	BOOL WINAPI hook_peekW(LPMSG m, HWND h, UINT mn, UINT mx, UINT rm)
	{
		BOOL r = g_orig_peekW(m, h, mn, mx, rm);
		on_frame();
		return r;
	}

	// Replace one IAT entry (module `dll`, function `name`) in the main exe's
	// import table with `hook`; returns the original pointer (or nullptr).
	void *hook_iat(const char *dll, const char *name, void *hook)
	{
		uint8_t *base = reinterpret_cast<uint8_t *>(GetModuleHandleA(nullptr));
		auto dos = reinterpret_cast<IMAGE_DOS_HEADER *>(base);
		auto nt = reinterpret_cast<IMAGE_NT_HEADERS *>(base + dos->e_lfanew);
		auto imp_dir = nt->OptionalHeader.DataDirectory[IMAGE_DIRECTORY_ENTRY_IMPORT];
		if (!imp_dir.VirtualAddress) return nullptr;
		auto imp = reinterpret_cast<IMAGE_IMPORT_DESCRIPTOR *>(base + imp_dir.VirtualAddress);
		for (; imp->Name; ++imp)
		{
			const char *mod = reinterpret_cast<const char *>(base + imp->Name);
			if (_stricmp(mod, dll) != 0) continue;
			auto thunk = reinterpret_cast<IMAGE_THUNK_DATA *>(base + imp->FirstThunk);
			auto orig = reinterpret_cast<IMAGE_THUNK_DATA *>(
				base + (imp->OriginalFirstThunk ? imp->OriginalFirstThunk : imp->FirstThunk));
			for (; orig->u1.AddressOfData; ++orig, ++thunk)
			{
				if (orig->u1.Ordinal & IMAGE_ORDINAL_FLAG) continue;
				auto ibn = reinterpret_cast<IMAGE_IMPORT_BY_NAME *>(base + orig->u1.AddressOfData);
				if (strcmp(reinterpret_cast<const char *>(ibn->Name), name) != 0) continue;
				DWORD old;
				VirtualProtect(&thunk->u1.Function, sizeof(void *), PAGE_READWRITE, &old);
				void *prev = reinterpret_cast<void *>(thunk->u1.Function);
				thunk->u1.Function = reinterpret_cast<uintptr_t>(hook);
				VirtualProtect(&thunk->u1.Function, sizeof(void *), old, &old);
				return prev;
			}
		}
		return nullptr;
	}
}

void install_controls_skip(bool is_us_version)
{
	if (!is_us_version)
	{
		log_info("controls-skip: not a US build, skipping (US_NV-specific)\n");
		return;
	}
	g_orig_peekA = reinterpret_cast<PeekMessageA_t>(hook_iat("user32.dll", "PeekMessageA", (void *)hook_peekA));
	g_orig_peekW = reinterpret_cast<PeekMessageW_t>(hook_iat("user32.dll", "PeekMessageW", (void *)hook_peekW));
	log_info("controls-skip: IAT hook PeekMessageA=%p PeekMessageW=%p\n",
	         (void *)g_orig_peekA, (void *)g_orig_peekW);
}
