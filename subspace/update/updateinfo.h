#pragma once

#include <cx/string.h>

/// What a program for this system is called in the file with the latest version
#if defined(_PLATFORM_WIN) && defined(_ARCH_X64)
#define UPDATE_PLATFORM _S"win64"
#elif defined(_PLATFORM_WIN) && defined(_ARCH_X86)
#define UPDATE_PLATFORM _S"win32"
#elif defined(_PLATFORM_MACOS)
#define UPDATE_PLATFORM _S"macos"
#elif defined(_ARCH_X64)
#define UPDATE_PLATFORM _S"linux64"
#else
#define UPDATE_PLATFORM _S"other"
#endif

/// The latest version, from the file on the website
typedef struct UpdateInfo {
    string version;    ///< as it is shown, such as 1.1 or 1.2-beta
    string page;       ///< where its changes are
    string url;        ///< a program that installs it, empty if there is none for this system
    int64 size;        ///< of that program, in bytes
    uint8 sha256[32];
} UpdateInfo;

/// Whether there is a key to check the file with
bool updateHasKey(_In_opt_ strref key);

/// Reads the file. Its first line is a signature of all that follows, which is JSON:
/// @code
///   { "product": "Subspace", "version": "1.1", "page": "https://...",
///     "files": { "win64": { "url": "https://...", "size": 4500000, "sha256": "..." } } }
/// @endcode
/// tools/signupdate.ps1 makes it.
/// @param out To be destroyed by the caller, also after a failure
/// @param key A public key to use in place of those in updatekey.h, for tests
/// @return false if it isn't signed with the right key, or something is missing
bool updateInfoParse(_Inout_ UpdateInfo* out, _In_opt_ strref text, _In_opt_ strref key);
void updateInfoDestroy(_Inout_ UpdateInfo* info);

/// @return Less than 0 if a is the older version, more if b is, 0 if they are the same
int32 versionCompare(_In_opt_ strref a, _In_opt_ strref b);
