#include "uniqueid.h"
#include <cx/digest/digest.h>
#include <cx/format.h>
#include <cx/suid/suid.h>
#include <cx/sys/hostid.h>
#include <cx/time.h>

// cx time of the UNIX epoch
#define UNIX_EPOCH 210866760000000000LL

static uint64 readUint64(const uint8* buf)
{
    uint64 ret = 0;
    for (int i = 0; i < 8; i++) ret = (ret << 8) | buf[i];
    return ret;
}

static void hashText(_Out_writes_all_(32) uint8 hash[32], strref text)
{
    Digest digest;
    digestInit(&digest, DIGEST_SHA256);
    digestUpdate(&digest, (const uint8*)strC(text), strLen(text));
    digestFinish(&digest, hash);
}

void uniqueidNew(_Inout_ string* out, UniqueIdKind kind)
{
    SUID id;
    suidGenPrivate(&id, (uint8)kind);
    suidEncode(out, &id);
}

bool uniqueidIs(strref text)
{
    SUID id;
    return strLen(text) == 26 && suidDecode(&id, text);
}

// The databases of all users depend on this. It must never give another result.
void uniqueidForRun(_Inout_ string* out, int64 start, int32 seed, _In_opt_ strref shiptype,
                    int32 difficulty, int32 nth)
{
    string text = 0;
    uint8 hash[32];

    strFormat(&text,
              _S"${int}/${int}/${string}/${int}/${int}",
              stvar(int64, start),
              stvar(int32, seed),
              stvar(strref, shiptype),
              stvar(int32, difficulty),
              stvar(int32, nth));
    hashText(hash, text);

    // the same layout as other SUIDs: the kind, milliseconds, then the computer and a random number
    uint64 ms = start > UNIX_EPOCH ? (uint64)(start - UNIX_EPOCH) / 1000 : 0;
    SUID id   = { .high = ((uint64)UNIQUEID_Run << 56) | ((ms & 0xFFFFFFFFFFFFULL) << 8) | hash[8],
                  .low  = readUint64(hash) };
    suidEncode(out, &id);
    strDestroy(&text);
}

void uniqueidForFork(_Inout_ string* out, strref run, strref install)
{
    string text = 0;
    uint8 hash[32];
    SUID id = { 0 };
    strNConcat(&text, run, _S"/", install);
    hashText(hash, text);
    if (!suidDecode(&id, run))
        id.high = (uint64)UNIQUEID_Run << 56;
    // it keeps the time
    id.high = (id.high & ~0xFFULL) | hash[8];
    id.low  = readUint64(hash);
    suidEncode(out, &id);
    strDestroy(&text);
}

void uniqueidInstall(_Inout_ string* out, Subspace* ss)
{
    string text = 0, path = 0;
    uint8 hash[32];
    HostID host;

    // Each computer that uses this directory has an id of its own in the settings
    hostId(&host);
    strFormat(&text,
              _S"${0uint(16,hex)}${0uint(16,hex)}${string}",
              stvar(uint64, host.id[0]),
              stvar(uint64, host.id[1]),
              stvar(string, ss->basedir));
    hashText(hash, text);
    strFormat(&path, _S"install/${0uint(16,hex)}", stvar(uint64, readUint64(hash)));

    ssdLockedTransaction(ss->settings)
    {
        if (!ssdStringOut(ss->settings, path, out) || strEmpty(*out)) {
            uniqueidNew(out, UNIQUEID_Install);
            ssdSet(ss->settings, path, true, stvar(string, *out));
        }
    }

    strDestroy(&text);
    strDestroy(&path);
}
