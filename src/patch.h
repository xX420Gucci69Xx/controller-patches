/****************************************************************************/
// FF8 Analog Movement Patch
//
// The hooking primitives in patch.cpp are a minimal, reduced port of the 
// equivalent helpers in FFNx (src/patch.cpp), by Aali132, quantumpencil, 
// Maxime Bacoux, myst6re, Chris Rizzitello, John Pritchard, Julian Xhokaxhiu
// and contributors: https://github.com/julianxhokaxhiu/FFNx. FFNx is licensed
// under the GNU GPLv3 (see LICENSE.TXT); as is this project.
/****************************************************************************/
#pragma once

#include <cstdint>

// Overwrite the 4-byte relative displacement of an existing CALL (0xE8) or
// JMP (0xE9) instruction at `offset` so it targets `func` instead. Does not
// touch the original callee's bytes, so the previous target function is
// still intact and callable directly via its own resolved address.
void replace_call(uint32_t offset, void *func);

// Overwrites the first 5 bytes at `offset` (the start of a whole function)
// with a JMP to `func`, i.e. a full function replacement rather than a
// single call-site redirect. Unlike replace_call, this destroys the
// original function's own prologue - only use it on a function whose
// original behavior doesn't need to be called through afterward.
void replace_function(uint32_t offset, void *func);

// Resolve the absolute target address of a CALL/JMP instruction located at
// base+offset (does not modify anything).
uint32_t get_relative_call(uint32_t base, uint32_t offset);

// Read a 32-bit value embedded in the instruction stream at base+offset
// (e.g. a MOV reg, [immediate] operand) without modifying anything.
uint32_t get_absolute_value(uint32_t base, uint32_t offset);
