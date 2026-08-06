/****************************************************************************/
// FF8 Analog Movement Patch
/****************************************************************************/
#include "patch.h"

#include <windows.h>
#include "log.h"

static uint8_t check_is_call(const char *name, uint32_t base, uint32_t offset, uint16_t instruction)
{
	if ((instruction & 0xFF) != 0xE8 && (instruction & 0xFF) != 0xE9 && instruction != 0x15FF)
	{
		log_warn("%s: unrecognized call/jmp opcode at %#x + %#x (%#x): %#x\n", name, base, offset, base + offset, instruction);
	}

	return instruction == 0x15FF ? 2 : 1;
}

void replace_function(uint32_t offset, void *func)
{
	DWORD dummy;

	VirtualProtect((void *)offset, 5, PAGE_EXECUTE_READWRITE, &dummy);

	*(unsigned char *)offset = 0xE9;
	*(uint32_t *)(offset + 1) = ((uint32_t)func - offset) - 5;
}

void replace_call(uint32_t offset, void *func)
{
	DWORD dummy;

	uint8_t size = check_is_call(__func__, offset, 0, *((uint16_t *)(offset)));

	VirtualProtect((void *)offset, size + 4, PAGE_EXECUTE_READWRITE, &dummy);

	*(uint32_t *)(offset + size) = ((uint32_t)func - offset) - (size + 4);
}

uint32_t get_relative_call(uint32_t base, uint32_t offset)
{
	uint16_t instruction = *((uint16_t *)(base + offset));

	uint8_t size = check_is_call(__func__, base, offset, instruction);

	return base + *((uint32_t *)(base + offset + size)) + offset + 4 + size;
}

uint32_t get_absolute_value(uint32_t base, uint32_t offset)
{
	return *((uint32_t *)(base + offset));
}
