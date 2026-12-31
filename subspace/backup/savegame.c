#include "savegame.h"

#define SAVEGAME_FORMAT 11   // of all versions of FTL since 1.6.1
#define PROFILE_FORMAT  9    // of all versions that have Advanced Edition
#define PROFILE_SHIPS   12
#define MAX_NAME        1024

typedef struct Reader {
    const uint8* p;
    size_t left;
    bool failed;
} Reader;

static int32 readInt(Reader* r)
{
    int32 ret = 0;
    if (r->left < 4) {
        r->failed = true;
        return 0;
    }
    memcpy(&ret, r->p, 4);
    r->p += 4;
    r->left -= 4;
    return ret;
}

static void readString(Reader* r, string* out)
{
    int32 len = readInt(r);
    if (r->failed || len < 0 || len > MAX_NAME || (size_t)len > r->left) {
        r->failed = true;
        return;
    }
    memcpy(strBuffer(out, len), r->p, len);
    strSetLen(out, len);
    r->p += len;
    r->left -= len;
}

bool savegameRead(_Out_ SaveGameInfo* out, _In_opt_ Buffer data)
{
    *out     = (SaveGameInfo) { 0 };
    Reader r = { .p = data ? data->data : NULL, .left = bufLen(data) };

    if (readInt(&r) != SAVEGAME_FORMAT)
        return false;
    readInt(&r);   // how the native random numbers are made
    readInt(&r);   // whether it has Advanced Edition
    out->difficulty = readInt(&r);
    out->ships      = readInt(&r);
    out->beacons    = readInt(&r);
    out->scrap      = readInt(&r);
    out->crew       = readInt(&r);
    readString(&r, &out->shipName);
    readString(&r, &out->shipType);
    out->sector = readInt(&r);

    if (r.failed)
        savegameDestroy(out);
    return !r.failed;
}

void savegameDestroy(_Inout_ SaveGameInfo* info)
{
    strDestroy(&info->shipName);
    strDestroy(&info->shipType);
}

int32 profileShips(_In_opt_ Buffer data)
{
    Reader r    = { .p = data ? data->data : NULL, .left = bufLen(data) };
    string name = 0;
    int32 ret   = 0;

    if (readInt(&r) != PROFILE_FORMAT)
        return -1;
    readInt(&r);   // whether the list of ships was opened
    int32 achievements = readInt(&r);
    for (int32 i = 0; i < achievements && !r.failed; i++) {
        readString(&r, &name);
        readInt(&r);   // the difficulty, and that for each layout of the ship
        if (strFind(name, 0, _S"_VICTORY") != -1) {
            for (int j = 0; j < 3; j++) readInt(&r);
        }
    }
    for (int32 i = 0; i < PROFILE_SHIPS; i++) {
        int32 unlocked = readInt(&r);
        int32 third    = readInt(&r);   // its third layout
        if ((unlocked & ~1) || (third & ~1))
            r.failed = true;
        ret += unlocked;
    }
    strDestroy(&name);
    return r.failed ? -1 : ret;
}
