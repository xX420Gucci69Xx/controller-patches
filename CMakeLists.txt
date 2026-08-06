cmake_minimum_required(VERSION 3.20)
project(ff8_analog_movement LANGUAGES CXX)

if(NOT CMAKE_SIZEOF_VOID_P EQUAL 4)
    message(FATAL_ERROR
        "FF8_EN.exe is a 32-bit process - configure with a Win32 generator, "
        "e.g.: cmake -B build -A Win32")
endif()

# Shared between both variants - see hooks.h for what's variant-specific
# (gated by the FF8_MOD_ANALOG_MOVEMENT compile definition set per target
# below) versus what's common to both (the DirectInput/XInput bridge).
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
    wbemuuid      # WMI, used to distinguish XInput-capable devices from legacy ones
    ole32
    oleaut32
)

# ---------------------------------------------------------------------------
# Variant 1: the full patch - DirectInput/XInput bridge + 360-degree analog
# movement hooks.
# ---------------------------------------------------------------------------
add_library(ff8_analog_movement SHARED ${FF8_MOD_COMMON_SOURCES})
target_compile_features(ff8_analog_movement PRIVATE cxx_std_17)
target_compile_definitions(ff8_analog_movement PRIVATE FF8_MOD_ANALOG_MOVEMENT)
target_link_libraries(ff8_analog_movement PRIVATE ${FF8_MOD_COMMON_LIBS})

# The 18 real AF3DN.P exports are forwarded via linker /export pragmas in
# exports.cpp, not a .def file - see that file's header comment for why.
# Output named distinctly from "AF3DN.P" so both variants can be built into
# the same directory without colliding - rename whichever you want to
# install to AF3DN.P (see README.md).
set_target_properties(ff8_analog_movement PROPERTIES
    OUTPUT_NAME "AF3DN_analog_movement"
    SUFFIX ".P"
)

# ---------------------------------------------------------------------------
# Variant 2: just the DirectInput/XInput bridge, no analog movement hooks.
# Its point is the bridge's side effect of accepting controller input while
# the game window doesn't have focus, which XInput does unconditionally
# (DirectInput's DISCL_FOREGROUND cooperative level, which vanilla FF8
# natively uses, has no equivalent in XInput at all) - see hooks.h/hooks.cpp.
# ---------------------------------------------------------------------------
add_library(ff8_background_input SHARED ${FF8_MOD_COMMON_SOURCES})
target_compile_features(ff8_background_input PRIVATE cxx_std_17)
target_link_libraries(ff8_background_input PRIVATE ${FF8_MOD_COMMON_LIBS})

set_target_properties(ff8_background_input PROPERTIES
    OUTPUT_NAME "AF3DN_background_input"
    SUFFIX ".P"
)
