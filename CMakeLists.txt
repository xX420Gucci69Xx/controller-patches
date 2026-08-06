cmake_minimum_required(VERSION 3.20)
project(ff8_analog_movement LANGUAGES CXX)

if(NOT CMAKE_SIZEOF_VOID_P EQUAL 4)
    message(FATAL_ERROR
        "FF8_EN.exe is a 32-bit process - configure with a Win32 generator, "
        "e.g.: cmake -B build -A Win32")
endif()

add_library(ff8_analog_movement SHARED
    src/dllmain.cpp
    src/hooks.cpp
    src/externals.cpp
    src/patch.cpp
    src/gamepad.cpp
    src/joystick.cpp
    src/log.cpp
    src/exports.cpp
)

target_compile_features(ff8_analog_movement PRIVATE cxx_std_17)

target_link_libraries(ff8_analog_movement PRIVATE
    Xinput9_1_0   # modern XInput controllers (preferred backend)
    dinput8       # legacy DirectInput fallback for non-XInput controllers
    dxguid        # GUIDs used by the DirectInput8 wrapper (IID_IDirectInput8, etc.)
    wbemuuid      # WMI, used to distinguish XInput-capable devices from legacy ones
    ole32
    oleaut32
)

# The 18 real AF3DN.P exports are forwarded via linker /export pragmas in
# exports.cpp, not a .def file - see that file's header comment for why.
set_target_properties(ff8_analog_movement PROPERTIES
    OUTPUT_NAME "AF3DN"
    SUFFIX ".P"
)
