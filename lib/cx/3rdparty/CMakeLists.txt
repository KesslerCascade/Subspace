# 3rdparty CMake philosohpy:
# Try to make as few changes as possible to the included library's CMakeLists.txt and override
# things here instead. While not always possible and sometimes edits need to be made, this
# helps reduce merge conflicts.

include (${CX_TOP_SOURCE_DIR}/cmake/buildtype.cmake)

if (CX_MIMALLOC)
set(MI_OVERRIDE          OFF CACHE INTERNAL "Override the standard malloc interface (e.g. define entry points for malloc() etc)" FORCE)
set(MI_OSX_INTERPOSE     OFF CACHE INTERNAL "Use interpose to override standard malloc on macOS" FORCE)
set(MI_OSX_ZONE          OFF CACHE INTERNAL "Use malloc zone to override standard malloc on macOS" FORCE)
set(MI_WIN_REDIRECT      OFF CACHE INTERNAL "Use redirection module ('mimalloc-redirect') on Windows if compiling mimalloc as a DLL" FORCE)
set(MI_BUILD_SHARED      OFF CACHE INTERNAL "Build shared library" FORCE)
set(MI_BUILD_STATIC      OFF CACHE INTERNAL "Build static library" FORCE)
set(MI_BUILD_OBJECT      ON  CACHE INTERNAL "Build object library" FORCE)
set(MI_BUILD_TESTS       OFF CACHE INTERNAL "Build test executables" FORCE)
if(CX_MIMALLOC_OPT_ARCH)
    set(MI_NO_OPT_ARCH   OFF CACHE INTERNAL "Do not use architecture specific optimizations" FORCE)
else()
    set(MI_NO_OPT_ARCH   ON  CACHE INTERNAL "Do not use architecture specific optimizations" FORCE)
endif()
if(DIAGNOSTIC)
    set(MI_GUARDED       ON  CACHE INTERNAL "Build with guard pages behind certain object allocations (implies MI_NO_PADDING=ON)" FORCE)
endif()
add_subdirectory(mimalloc)
# Remove mimalloc's built-in MI_SECURE nad MI_DEBUG definitions
get_target_property(mi_obj_defines mimalloc-obj COMPILE_DEFINITIONS)
list(FILTER mi_obj_defines EXCLUDE REGEX "^MI_(DEBUG|SECURE)=[0-9]+$|^\\$<IF:\\$<CONFIG:Debug>,MI_DEBUG=|^NDEBUG=1>$")
set_property(TARGET mimalloc-obj PROPERTY COMPILE_DEFINITIONS "${mi_obj_defines}")
if(EMSCRIPTEN)
    # cx gives wasm a fixed heap (-sINITIAL_MEMORY); growing it with -pthread is a link warning.
    get_target_property(mi_obj_links mimalloc-obj INTERFACE_LINK_LIBRARIES)
    list(FILTER mi_obj_links EXCLUDE REGEX "ALLOW_MEMORY_GROWTH")
    set_property(TARGET mimalloc-obj PROPERTY INTERFACE_LINK_LIBRARIES "${mi_obj_links}")
endif()
if(CMAKE_C_COMPILER_ID STREQUAL "GNU")
    # GCC can't see that an invalid heap handle never reaches the profiler's atomic load.
    set_source_files_properties(mimalloc/src/profile/sample-profile.c TARGET_DIRECTORY mimalloc-obj
        PROPERTIES COMPILE_OPTIONS -Wno-stringop-overflow)
endif()
target_compile_definitions(mimalloc-obj PRIVATE
    # Without VirtualAlloc2 (Windows before 10) every aligned OS allocation warns.
    MI_NO_ALIGN_FALLBACK_WARNING
    $<${isdebug}:MI_DEBUG=3>
    $<${isdev}:MI_DEBUG=2>
    $<${isrelease}:MI_DEBUG=0>
    $<${isrelease}:MI_SECURE=4>)
add_library(mimalloc ALIAS mimalloc-obj)
endif() # CX_MIMALLOC

if (CX_TLS)
set(ENABLE_PROGRAMS OFF CACHE INTERNAL "Build Mbed TLS programs." FORCE)
set(ENABLE_TESTING  OFF CACHE INTERNAL "Build Mbed TLS tests." FORCE)
# The vendored tree comes from the release tarball, which ships every generated
# source. Nothing here needs Perl, Python or jinja2.
set(GEN_FILES       OFF CACHE INTERNAL "Generate the auto-generated files as needed" FORCE)
# Forwarded to TF_PSA_CRYPTO_FATAL_WARNINGS by mbedtls' CMakeLists.txt. cx's own
# warning flags reach these targets, and upstream's -Werror on top of them turns
# any new cx header warning into a third-party build failure.
set(MBEDTLS_FATAL_WARNINGS OFF CACHE INTERNAL "Compiler warnings treated as errors" FORCE)
set(INSTALL_MBEDTLS_HEADERS       OFF CACHE INTERNAL "Install Mbed TLS headers." FORCE)
set(INSTALL_TF_PSA_CRYPTO_HEADERS OFF CACHE INTERNAL "Install TF PSA Crypto headers." FORCE)

# USE_STATIC_* stays ON: all the target-naming logic in objlib.cmake,
# drivers/driver.cmake and the everest/p256-m CMakeLists is keyed on it.
set(USE_STATIC_MBEDTLS_LIBRARY       ON CACHE INTERNAL "Build Mbed TLS static library." FORCE)
set(USE_OBJECT_MBEDTLS_LIBRARY       ON CACHE INTERNAL "Build Mbed TLS object library." FORCE)
set(USE_STATIC_TF_PSA_CRYPTO_LIBRARY ON CACHE INTERNAL "Build TF-PSA-Crypto static library." FORCE)
set(USE_OBJECT_TF_PSA_CRYPTO_LIBRARY ON CACHE INTERNAL "Build TF-PSA-Crypto object library." FORCE)

set(MBEDTLS_USER_CONFIG_FILE       "${CX_TOP_SOURCE_DIR}/cxtls/include/cxtls_mbedtls_config.h"
    CACHE FILEPATH "Mbed TLS user config file (appended to default)." FORCE)
set(TF_PSA_CRYPTO_USER_CONFIG_FILE "${CX_TOP_SOURCE_DIR}/cxtls/include/cxtls_crypto_config.h"
    CACHE FILEPATH "TF-PSA-Crypto user config file (appended to default)." FORCE)

add_subdirectory(mbedtls EXCLUDE_FROM_ALL)

set(cx_mbedtls_targets
    tfpsacrypto mbedx509 mbedtls
    platform extras utilities
    builtin everest p256-m pqcp)
foreach(t IN LISTS cx_mbedtls_targets)
    target_include_directories(${t} PRIVATE ${CX_TOP_SOURCE_DIR} ${CX_TOP_SOURCE_DIR}/cx/include)
    target_compile_definitions(${t} PRIVATE
        $<${isdebug}:DEBUG_LEVEL=2>
        $<${isdev}:DEBUG_LEVEL=1>
        $<${isrelease}:DEBUG_LEVEL=0>)
endforeach()
endif() # CX_TLS

if (CX_LUA)
add_subdirectory(lua)
endif() # CX_LUA

organize_targets(CLEAR_FOLDER PREPEND 3rdparty)
