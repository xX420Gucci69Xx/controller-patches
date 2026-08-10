#pragma once

// Which of the 4 build variants this is (see CMakeLists.txt) - single
// source of truth for the log filename/prefix and the DllMain log line.
#if defined(FF8_MOD_ANALOG_MOVEMENT) && defined(FF8_MOD_TURBO)
#define FF8_MOD_NAME "ff8_analog_turbo"
#elif defined(FF8_MOD_ANALOG_MOVEMENT)
#define FF8_MOD_NAME "ff8_analog_movement"
#elif defined(FF8_MOD_TURBO)
#define FF8_MOD_NAME "ff8_turbo"
#else
#define FF8_MOD_NAME "ff8_background_input"
#endif

// Writes to FF8_MOD_NAME ".log" next to the game exe, and to the debugger
// (visible in DebugView / a debugger's Output window).
void log_init();
void log_info(const char *fmt, ...);
void log_warn(const char *fmt, ...);
