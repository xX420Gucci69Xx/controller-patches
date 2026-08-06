#include "log.h"

#include <windows.h>
#include <cstdio>
#include <cstdarg>

static FILE *g_log_file = nullptr;

static void log_write(const char *prefix, const char *fmt, va_list args)
{
	char msg[1024];
	vsnprintf(msg, sizeof(msg), fmt, args);

	char line[1100];
	snprintf(line, sizeof(line), "[ff8_analog_movement] %s%s", prefix, msg);

	OutputDebugStringA(line);

	if (g_log_file)
	{
		fputs(line, g_log_file);
		fflush(g_log_file);
	}
}

void log_init()
{
	if (!g_log_file)
	{
		g_log_file = fopen("ff8_analog_movement.log", "a");
	}
}

void log_info(const char *fmt, ...)
{
	va_list args;
	va_start(args, fmt);
	log_write("", fmt, args);
	va_end(args);
}

void log_warn(const char *fmt, ...)
{
	va_list args;
	va_start(args, fmt);
	log_write("WARNING: ", fmt, args);
	va_end(args);
}
