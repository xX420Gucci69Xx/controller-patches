#pragma once

// Writes to ff8_analog_movement.log next to the game exe,
// and to the debugger (visible in DebugView / a debugger's Output window).
void log_init();
void log_info(const char *fmt, ...);
void log_warn(const char *fmt, ...);
