cmake_minimum_required(VERSION 3.20)
project(ff8_analog_movement LANGUAGES CXX)

if(NOT CMAKE_SIZEOF_VOID_P EQUAL 4)
    message(FATAL_ERROR
        "FF8_EN.exe is a 32-bit process - configure with a Win32 generator, "
        "e.g.: cmake -B build -A Win32")
endif()

# Shared by all 4 variants - see hooks.h for what's variant-specific (gated
# by the FF8_MOD_* compile definitions passed to add_ff8_mod_variant below)
# versus what's common to all (the DirectInput/XInput bridge).
set(FF8_MOD_COMMON_SOURCES
    src/dllmain.cpp
    src/hooks.cpp
    src/externals.cpp
    src/patch.cpp
    src/gamepad.cpp
    src/joystick.cpp
    src/log.cpp
    src/exports.cpp
)

set(FF8_MOD_COMMON_LIBS
    Xinput9_1_0   # modern XInput controllers (preferred backend)
    dinput8       # legacy DirectInput fallback for non-XInput controllers
    dxguid        # GUIDs used by the DirectInput8 wrapper (IID_IDirectInput8, etc.)
)

# add_ff8_mod_variant(<target> <output name> [DEFS...]) - same sources/libs,
# just a different set of FF8_MOD_* compile definitions and output name.
# The 18 real AF3DN.P exports are forwarded via linker /export pragmas in
# exports.cpp, not a .def file - see that file's header comment for why.
# Each variant's output is named distinctly from "AF3DN.P" so all 4 can be
# built into the same directory without colliding - rename whichever you
# want to install to AF3DN.P (see README.md).
function(add_ff8_mod_variant target output_name)
    add_library(${target} SHARED ${FF8_MOD_COMMON_SOURCES})
    target_compile_features(${target} PRIVATE cxx_std_17)
    target_compile_definitions(${target} PRIVATE ${ARGN})
    target_link_libraries(${target} PRIVATE ${FF8_MOD_COMMON_LIBS})
    set_target_properties(${target} PROPERTIES OUTPUT_NAME "${output_name}" SUFFIX ".P")
endfunction()

# Variant 1: just the DirectInput/XInput bridge. Its point is the bridge's
# side effect of accepting controller input while the game window doesn't
# have focus, which XInput does unconditionally (DirectInput's
# DISCL_FOREGROUND cooperative level, which vanilla FF8 natively uses, has
# no equivalent in XInput at all) - see hooks.h/hooks.cpp.
add_ff8_mod_variant(ff8_background_input AF3DN_background_input)

# Variant 2: background input + 360-degree analog movement.
add_ff8_mod_variant(ff8_analog_movement AF3DN_analog_movement FF8_MOD_ANALOG_MOVEMENT)

# Variant 3: background input + turbo (held face button rapid-fires).
add_ff8_mod_variant(ff8_turbo AF3DN_turbo FF8_MOD_TURBO)

# Variant 4: background input + analog movement + turbo.
add_ff8_mod_variant(ff8_analog_turbo AF3DN_analog_turbo FF8_MOD_ANALOG_MOVEMENT FF8_MOD_TURBO)
