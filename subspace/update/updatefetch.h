#pragma once

#include <cx/buffer.h>
#include <cx/string.h>
#include <cx/thread.h>

/// Called now and then during a download
/// @param done Bytes so far
/// @param total Bytes in all, or -1 if the server doesn't say
typedef void (*UpdateProgress)(uint64 done, int64 total, void* ctx);

/// Gets a file from the web into memory, and waits for it. Blocks for as long as it takes, so not
/// for the UI thread.
/// @param out The file; to be destroyed by the caller
/// @param limit How large it may be, in bytes
/// @param cancel Ends it when it becomes true
/// @return false if it couldn't be had, for a reason that is in the log
bool updateFetch(_Inout_ Buffer* out, _In_opt_ strref url, size_t limit,
                 _In_ atomic(bool)* cancel, _In_opt_ UpdateProgress progress, _In_opt_ void* ctx);

/// Whether the system trusts a server's certificate, for a system whose own store can't just be read.
///
/// Windows gets most root certificates only once it needs them itself, so on a new installation the
/// one that a server uses may not be there to be read, and asking about the server is what gets it.
/// @param certs The certificates that the server sent, its own first
/// @param lens How long each of them is
bool certTrusted(_In_reads_(n) const uint8* const* certs, _In_reads_(n) const size_t* lens, int n);
