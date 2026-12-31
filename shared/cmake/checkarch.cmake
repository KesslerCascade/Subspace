# Stops when the compiler is for another architecture than the preset, as in the wrong Visual Studio
# prompt. The presets have no condition for that: CMake Tools would check it against the environment
# that VS Code was started from, not the one that it sets up for the preset. SUBSPACE_ARCH is in the
# environment because CMake empties its cache when the compiler changes.
if (MSVC AND DEFINED ENV{SUBSPACE_ARCH})
    string(TOLOWER "${CMAKE_C_COMPILER_ARCHITECTURE_ID}" compiler_arch)
    if (NOT compiler_arch STREQUAL "$ENV{SUBSPACE_ARCH}")
        message(FATAL_ERROR "This preset is for $ENV{SUBSPACE_ARCH}, but the compiler is for ${compiler_arch}:\n"
            "  ${CMAKE_C_COMPILER}\n"
            "Use the $ENV{SUBSPACE_ARCH} Native Tools Command Prompt, and add --fresh the first time.")
    endif()
endif()
