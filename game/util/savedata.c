#include "savedata.h"

#include <cx/digest/digest.h>
#include <cx/fs.h>
#include <cx/xalloc.h>

#include "feature/seededruns.h"
#include "log/gamelog.h"

#define SAVEDATA_MAGIC   0x44535353   // SSSD
#define SAVEDATA_VERSION 1
#define MAX_SAVEDATA     65536
#define MAX_SAVEGAME     (16 * 1024 * 1024)
#define SAVEHASH_SIZE    32

typedef struct SaveDataHeader {
    uint32_t magic;
    uint32_t version;
    uint32_t savesize;   // of the saved game that this belongs to
    uint32_t reserved;
    uint8_t savehash[SAVEHASH_SIZE];   // SHA-256
} SaveDataHeader;

typedef struct SaveDataBlock {
    uint32_t id;
    uint32_t size;
} SaveDataBlock;

static SaveDataModule* modules[] = { &SeededRuns_savedata, NULL };

static void dataPath(string* out, strref savefile)
{
    pathFromPlatform(out, savefile);
    strAppend(out, _S".subspace");
}

static uint8_t* readAll(strref path, size_t maxsize, size_t* size)
{
    uint8_t* buf = NULL;
    FSStat stat;

    if (fsStat(path, &stat) != FS_File || stat.size > maxsize)
        return NULL;

    FSFile* file = fsOpen(path, FS_Read);
    if (!file)
        return NULL;

    *size = 0;
    buf   = xaAlloc((size_t)stat.size + 1);
    if (!fsRead(file, buf, (size_t)stat.size, size) || *size != (size_t)stat.size)
        xaDestroy(&buf);

    fileClose(&file);
    return buf;
}

// Fills in the size and the hash of a saved game
static bool identify(SaveDataHeader* hdr, strref savefile)
{
    string path = 0;
    size_t size;

    pathFromPlatform(&path, savefile);
    uint8_t* save = readAll(path, MAX_SAVEGAME, &size);
    strDestroy(&path);
    if (!save)
        return false;

    hdr->savesize = (uint32_t)size;

    Digest digest;
    digestInit(&digest, DIGEST_SHA256);
    digestUpdate(&digest, save, (uint32_t)size);
    digestFinish(&digest, hdr->savehash);
    xaFree(save);
    return true;
}

void saveDataWrite(strref savefile)
{
    uint8_t* buf       = xaAlloc(MAX_SAVEDATA);
    size_t len         = sizeof(SaveDataHeader);
    SaveDataHeader hdr = { .magic = SAVEDATA_MAGIC, .version = SAVEDATA_VERSION };

    for (SaveDataModule** m = modules; *m; m++) {
        if (len + sizeof(SaveDataBlock) + (*m)->size > MAX_SAVEDATA || !(*m)->save())
            continue;

        SaveDataBlock block = { .id = (*m)->id, .size = (*m)->size };
        memcpy(buf + len, &block, sizeof(block));
        memcpy(buf + len + sizeof(block), (*m)->data, block.size);
        len += sizeof(block) + block.size;
    }

    if (len == sizeof(SaveDataHeader)) {
        saveDataDelete(savefile);
    } else if (identify(&hdr, savefile)) {
        string path = 0;
        dataPath(&path, savefile);
        memcpy(buf, &hdr, sizeof(hdr));

        FSFile* file = fsOpen(path, FS_Overwrite);
        if (!file || !fsWrite(file, buf, len, NULL))
            logFmt(Error, _S"Could not write ${string}", stvar(strref, path));
        if (file)
            fileClose(&file);
        strDestroy(&path);
    }

    xaFree(buf);
}

SaveDataResult saveDataLoad(strref savefile)
{
    SaveDataResult ret = SAVEDATA_NONE;
    string path        = 0;
    size_t len;

    dataPath(&path, savefile);
    uint8_t* buf = readAll(path, MAX_SAVEDATA, &len);
    strDestroy(&path);
    if (!buf)
        return ret;

    SaveDataHeader hdr;
    SaveDataHeader save = { 0 };
    if (len < sizeof(hdr))
        goto out;
    memcpy(&hdr, buf, sizeof(hdr));
    if (hdr.magic != SAVEDATA_MAGIC || hdr.version != SAVEDATA_VERSION)
        goto out;

    if (!identify(&save, savefile) || save.savesize != hdr.savesize ||
        memcmp(save.savehash, hdr.savehash, SAVEHASH_SIZE) != 0) {
        ret = SAVEDATA_CHANGED;
        goto out;
    }

    size_t pos = sizeof(hdr);
    while (len - pos >= sizeof(SaveDataBlock)) {
        SaveDataBlock block;
        memcpy(&block, buf + pos, sizeof(block));
        pos += sizeof(block);
        if (block.size > len - pos)
            break;

        for (SaveDataModule** m = modules; *m; m++) {
            if ((*m)->id == block.id) {
                memset((*m)->data, 0, (*m)->size);
                memcpy((*m)->data, buf + pos, min(block.size, (*m)->size));
                (*m)->load();
            }
        }
        pos += block.size;
    }
    ret = SAVEDATA_LOADED;

out:
    xaFree(buf);
    return ret;
}

void saveDataDelete(strref savefile)
{
    string path = 0;
    dataPath(&path, savefile);
    if (fsExist(path))
        fsDelete(path);
    strDestroy(&path);
}
