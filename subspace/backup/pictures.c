#include <cx/format.h>
#include <cx/log.h>
#include <cx/serialize/jsonout.h>
#include <cx/time.h>
#include <sqlite3.h>
#include <stdarg.h>
#include "backup/backup_private.h"
#include "backup/record.h"
#include "backup/restore.h"
#include "util/uniqueid.h"

// Screenshots, in a folder for each computer that has its name, as people look for them there. Nothing
// else is in it. What the others have to know is in a list, computers/<installation>.files:
//
//   folder   the name of the folder in screenshots
//   id       of the list. The numbers start again with another one.
//   next     the number that the next one gets
//   files    each with its number n, name, size, sha256, and the run in whose folder it was, if any
//
// The others go through it by number, and only remember how far they got. This computer remembers what
// is in its own folders and where it came from, so that nothing goes around in circles. That is in
// cache/screenshots.db, which can be made again from the lists.

#define CACHE_PICTURES _S"/cache/screenshots.db"
#define SETTING_TAKEN  _S"backup/screenshotstaken/"   // <installation>/<other>: its list, and the number
#define WAIT_LIMIT     timeS(30 * 24 * 60 * 60LL)   // for a file that is in a list, but not there
#define MISSING_LIMIT  timeS(3 * 24 * 60 * 60LL)    // until one of ours that isn't there is taken from the list
#define SLOW_READ      timeS(5)

typedef struct Pictures {
    Backup* self;
    sqlite3* db;        // of the runs
    sqlite3* cache;
    string folder;      // in screenshots, or empty
    string base;        // the name that it was made from
    string id;
    int64 next;
    bool dirty;         // the list has to be written
    bool stopped;
} Pictures;

// A line of a list
typedef struct Picture {
    int64 n;
    string name;        // with the folder it is in, if it's from one of a run
    string run;
    string hash;
    int64 size;
} Picture;

enum TakeResult {
    TAKE_Done,
    TAKE_Wait,
    TAKE_Never,
};

static void pictureDestroy(Picture* pic)
{
    strDestroy(&pic->name);
    strDestroy(&pic->run);
    strDestroy(&pic->hash);
}

/* ---------- The cache ---------- */

static const char* schema =
    "CREATE TABLE IF NOT EXISTS meta (key TEXT PRIMARY KEY, val TEXT);"
    // what is in the folder of this computer
    "CREATE TABLE IF NOT EXISTS mine (n INTEGER PRIMARY KEY, name TEXT, run TEXT, size INT, hash TEXT, missing INT DEFAULT 0);"
    // the screenshots that exist here, and the computer they came from
    "CREATE TABLE IF NOT EXISTS here (path TEXT PRIMARY KEY COLLATE NOCASE, size INT, time INT, hash TEXT, origin TEXT, pass INT);"
    // numbers in others' lists whose files weren't there
    "CREATE TABLE IF NOT EXISTS waiting (install TEXT, n INT, since INT, PRIMARY KEY (install, n));"
    // the lists as they were last read
    "CREATE TABLE IF NOT EXISTS lists (install TEXT PRIMARY KEY, size INT, time INT, folder TEXT);";

// @param types One for each of the parameters: s for a string, i for an int64
static sqlite3_stmt* query(sqlite3* db, const char* sql, const char* types, ...)
{
    sqlite3_stmt* s = NULL;
    va_list args;
    if (sqlite3_prepare_v2(db, sql, -1, &s, NULL) != SQLITE_OK) {
        logFmt(Error, _S"Backup: ${string}", stvar(strref, (strref)sqlite3_errmsg(db)));
        return NULL;
    }
    va_start(args, types);
    for (int i = 0; types[i]; i++) {
        if (types[i] == 's')
            sqlite3_bind_text(s, i + 1, strC(va_arg(args, strref)), -1, SQLITE_TRANSIENT);
        else
            sqlite3_bind_int64(s, i + 1, va_arg(args, int64));
    }
    va_end(args);
    return s;
}

static bool done(sqlite3_stmt* s)
{
    bool ret = s && sqlite3_step(s) == SQLITE_DONE;
    sqlite3_finalize(s);
    return ret;
}

static bool row(sqlite3_stmt* s)
{
    return s && sqlite3_step(s) == SQLITE_ROW;
}

static void textCol(string* out, sqlite3_stmt* s, int col)
{
    const char* text = (const char*)sqlite3_column_text(s, col);
    strClear(out);
    if (text)
        strCopy(out, (strref)text);
}

static void getMeta(Pictures* p, string* out, strref key)
{
    sqlite3_stmt* s = query(p->cache, "SELECT val FROM meta WHERE key = ?", "s", key);
    strClear(out);
    if (row(s))
        textCol(out, s, 0);
    sqlite3_finalize(s);
}

static void setMeta(Pictures* p, strref key, strref val)
{
    done(query(p->cache, "INSERT OR REPLACE INTO meta VALUES (?, ?)", "ss", key, val));
}

static void listPath(Backup* self, string* out, strref install)
{
    strNConcat(out, self->root, _S"/computers/", install, _S".files");
}

static void folderPath(Pictures* p, string* out, strref folder, strref name)
{
    strNConcat(out, p->self->root, _S"/screenshots/", folder, strEmpty(name) ? _S"" : _S"/", name);
}

static bool readLine(SSDNode* list, int32 idx, Picture* out)
{
    string path = 0;
    strFormat(&path, _S"files[${int}]/n", stvar(int32, idx));
    out->n = ssdVal(int64, list, path, 0);
    strFormat(&path, _S"files[${int}]/name", stvar(int32, idx));
    ssdStringOut(list, path, &out->name);
    strFormat(&path, _S"files[${int}]/run", stvar(int32, idx));
    if (!ssdStringOut(list, path, &out->run))
        strClear(&out->run);
    strFormat(&path, _S"files[${int}]/sha256", stvar(int32, idx));
    ssdStringOut(list, path, &out->hash);
    strFormat(&path, _S"files[${int}]/size", stvar(int32, idx));
    out->size = ssdVal(int64, list, path, 0);
    strDestroy(&path);
    return out->n > 0 && !strEmpty(out->name);
}

// Starts with the list that is in the folder, if this computer has one there
static void newRoot(Pictures* p)
{
    string path = 0, folder = 0;
    logFmt(Verbose, _S"Backup: Screenshots go to ${string}", stvar(string, p->self->root));
    // what came from others stays known, as they have it in their lists there too
    sqlite3_exec(p->cache,
                 "DELETE FROM meta; DELETE FROM mine; DELETE FROM waiting; DELETE FROM lists; DELETE FROM here WHERE origin = '';",
                 NULL,
                 NULL,
                 NULL);
    listPath(p->self, &path, p->self->install);
    SSDNode* list = bkReadJson(path);
    strClear(&p->folder);
    strClear(&p->base);
    p->next = 1;
    if (list) {
        Picture pic = { 0 };
        ssdStringOut(list, _S"folder", &p->folder);
        ssdStringOut(list, _S"base", &p->base);
        ssdStringOut(list, _S"id", &p->id);
        p->next     = ssdVal(int64, list, _S"next", 1);
        int32 count = ssdCount(list, _S"files", false);
        for (int32 i = 0; i < count; i++) {
            if (readLine(list, i, &pic))
                done(query(p->cache,
                           "INSERT OR REPLACE INTO mine (n, name, run, size, hash) VALUES (?, ?, ?, ?, ?)",
                           "issis",
                           pic.n,
                           pic.name,
                           pic.run,
                           pic.size,
                           pic.hash));
        }
        pictureDestroy(&pic);
    }
    if (!list || strEmpty(p->id) || (!strEmpty(p->folder) && !bkSafeName(p->folder))) {
        uniqueidNew(&p->id, UNIQUEID_Copy);
        strClear(&p->folder);
    }
    objRelease(&list);
    setMeta(p, _S"root", p->self->root);
    setMeta(p, _S"install", p->self->install);
    setMeta(p, _S"folder", p->folder);
    setMeta(p, _S"base", p->base);
    setMeta(p, _S"id", p->id);
    strFromInt64(&path, p->next, 10);
    setMeta(p, _S"next", path);
    strDestroy(&path);
    strDestroy(&folder);
}

static bool openCache(Pictures* p, Backup* self, sqlite3* db)
{
    string path = 0, native = 0, root = 0, install = 0, next = 0;
    *p = (Pictures) { .self = self, .db = db };
    strConcat(&path, self->ss->basedir, CACHE_DIR);
    if (!fsIsDir(path))
        fsCreateAll(path);
    strConcat(&path, self->ss->basedir, CACHE_PICTURES);
    pathToPlatform(&native, path);
    for (int i = 0; i < 2 && !p->cache; i++) {
        if (sqlite3_open_v2(strC(native), &p->cache, SQLITE_OPEN_READWRITE | SQLITE_OPEN_CREATE, NULL) != SQLITE_OK ||
            sqlite3_exec(p->cache, "PRAGMA synchronous = NORMAL", NULL, NULL, NULL) != SQLITE_OK ||
            sqlite3_exec(p->cache, schema, NULL, NULL, NULL) != SQLITE_OK) {
            sqlite3_close(p->cache);
            p->cache = NULL;
            if (fsExist(path))
                fsDelete(path);   // it's only a cache
        }
    }
    if (p->cache) {
        getMeta(p, &root, _S"root");
        getMeta(p, &install, _S"install");
        if (!strEq(root, self->root) || !strEq(install, self->install)) {
            newRoot(p);
        } else {
            getMeta(p, &p->folder, _S"folder");
            getMeta(p, &p->base, _S"base");
            getMeta(p, &p->id, _S"id");
            getMeta(p, &next, _S"next");
            strToInt64(&p->next, next, 10, false);
        }
    } else {
        logFmt(Error, _S"Backup: Can't open ${string}", stvar(string, path));
    }
    strDestroy(&path);
    strDestroy(&native);
    strDestroy(&root);
    strDestroy(&install);
    strDestroy(&next);
    return p->cache != NULL;
}

// Writes the list of what is in the folder of this computer
static void writeList(Pictures* p)
{
    string path = 0, text = 0;
    SSDNode* list  = ssdCreateHashtable();
    SSDNode* files = ssdCreateArray();
    ssdSet(list, _S"format", true, stvar(int32, BACKUP_FORMAT));
    ssdSet(list, _S"id", true, stvar(string, p->id));
    ssdSet(list, _S"folder", true, stvar(string, p->folder));
    ssdSet(list, _S"base", true, stvar(string, p->base));
    ssdSet(list, _S"next", true, stvar(int64, p->next));
    sqlite3_stmt* s = query(p->cache, "SELECT n, name, run, size, hash FROM mine ORDER BY n", "");
    while (row(s)) {
        SSDNode* node = ssdCreateHashtable();
        ssdSet(node, _S"n", true, stvar(int64, sqlite3_column_int64(s, 0)));
        textCol(&text, s, 1);
        ssdSet(node, _S"name", true, stvar(string, text));
        textCol(&text, s, 2);
        if (!strEmpty(text))
            ssdSet(node, _S"run", true, stvar(string, text));
        ssdSet(node, _S"size", true, stvar(int64, sqlite3_column_int64(s, 3)));
        textCol(&text, s, 4);
        ssdSet(node, _S"sha256", true, stvar(string, text));
        ssdAppend(files, NULL, false, stvar(object, node));
        objRelease(&node);
    }
    sqlite3_finalize(s);
    ssdGraft(list, _S"files", files, NULL);

    strConcat(&path, p->self->root, _S"/computers");
    bool ret = fsIsDir(path) || fsCreateAll(path);
    listPath(p->self, &path, p->self->install);
    if (ret && bkWriteJson(path, list)) {
        p->dirty = false;
        setMeta(p, _S"dirty", _S"");
    } else {
        logFmt(Error, _S"Backup: Can't write ${string}", stvar(string, path));
    }
    objRelease(&files);
    objRelease(&list);
    strDestroy(&path);
    strDestroy(&text);
}

static void setDirty(Pictures* p)
{
    // it's written later, but not forgotten if that fails
    if (!p->dirty)
        setMeta(p, _S"dirty", _S"1");
    p->dirty = true;
}

static void closeCache(Pictures* p)
{
    string was = 0;
    if (p->cache) {
        getMeta(p, &was, _S"dirty");
        if (p->dirty || !strEmpty(was))
            writeList(p);
        sqlite3_close(p->cache);
    }
    strDestroy(&p->folder);
    strDestroy(&p->base);
    strDestroy(&p->id);
    strDestroy(&was);
}

/* ---------- Others' lists ---------- */

static void listOthers(Backup* self, sa_string* out)
{
    string dir = 0, install = 0;
    sa_string names;
    strConcat(&dir, self->root, _S"/computers");
    bkListFiles(&names, dir, _S"", _S".files");
    saInit(out, string, 4);
    foreach (sarray, idx, string, name, names) {
        pathRemoveExt(&install, name);
        // a copy that a sync program has made has more in its name
        if (!strEq(install, self->install) && uniqueidIs(install))
            saPush(out, string, install);
    }
    saDestroy(&names);
    strDestroy(&dir);
    strDestroy(&install);
}

static bool statList(Backup* self, strref install, FSStat* stat)
{
    string path = 0;
    listPath(self, &path, install);
    bool ret = fsStat(path, stat) == FS_File;
    strDestroy(&path);
    return ret;
}

static bool sameList(Pictures* p, strref install, const FSStat* stat)
{
    sqlite3_stmt* s = query(p->cache,
                            "SELECT 1 FROM lists WHERE install = ? AND size = ? AND time = ?",
                            "sii",
                            install,
                            (int64)stat->size,
                            stat->modified);
    bool ret        = row(s);
    sqlite3_finalize(s);
    return ret;
}

static bool isWaiting(Pictures* p, strref install)
{
    sqlite3_stmt* s = query(p->cache, "SELECT 1 FROM waiting WHERE install = ?", "s", install);
    bool ret        = row(s);
    sqlite3_finalize(s);
    return ret;
}

static SSDNode* readList(Pictures* p, strref install)
{
    string path = 0;
    listPath(p->self, &path, install);
    SSDNode* ret = bkReadJson(path);
    strDestroy(&path);
    if (ret && ssdVal(int32, ret, _S"format", 0) > BACKUP_FORMAT)
        objRelease(&ret);
    return ret;
}

/* ---------- The name of the folder ---------- */

static void folderName(Backup* self, string* out)
{
    string name = 0;
    backupGetName(self, &name);
    if (strEmpty(name))
        computerName(&name);
    // what a folder can't have in its name
    static const char bad[] = "\\/:*?\"<>|";
    for (int i = 0; bad[i]; i++) strReplaceChar(&name, name, bad[i], '-');
    strTrim(&name, name, _S" .");
    strDup(out, bkSafeName(name) ? name : _S"Computer");
    strDestroy(&name);
}

// Whether another computer has a folder of this name
static bool isClaimed(Pictures* p, strref folder)
{
    bool ret     = false;
    string other = 0;
    sa_string installs;
    listOthers(p->self, &installs);
    foreach (sarray, idx, string, install, installs) {
        SSDNode* list = readList(p, install);
        if (list && ssdStringOut(list, _S"folder", &other) && strEqi(other, folder))
            ret = true;
        objRelease(&list);
        if (ret)
            break;
    }
    saDestroy(&installs);
    strDestroy(&other);
    return ret;
}

static void freeFolder(Pictures* p, string* out, strref base)
{
    string path = 0;
    strDup(out, base);
    for (int32 i = 2;; i++) {
        folderPath(p, &path, *out, NULL);
        if (!fsExist(path) && !isClaimed(p, *out))
            break;
        strFormat(out, _S"${string} (${int})", stvar(strref, base), stvar(int32, i));
    }
    strDestroy(&path);
}

// Whether two computers have chosen the same folder before they knew of each other. One of them has to go.
static bool hasToGo(Pictures* p)
{
    sqlite3_stmt* s = query(p->cache,
                            "SELECT 1 FROM lists WHERE folder = ? COLLATE NOCASE AND install < ?",
                            "ss",
                            p->folder,
                            p->self->install);
    bool ret        = !strEmpty(p->folder) && row(s);
    sqlite3_finalize(s);
    return ret;
}

static bool makeParent(strref path)
{
    string dir = 0;
    pathParent(&dir, path);
    bool ret = fsIsDir(dir) || fsCreateAll(dir);
    strDestroy(&dir);
    return ret;
}

// Removes the folders that have nothing in them
static void removeEmpty(strref dir)
{
    string path = 0;
    sa_string dirs;
    bkListDirs(&dirs, dir);
    foreach (sarray, idx, string, name, dirs) {
        pathJoin(&path, dir, name);
        fsRemoveDir(path);
    }
    saDestroy(&dirs);
    if (fsIsDir(dir))
        fsRemoveDir(dir);
    strDestroy(&path);
}

// Moves only the files of this computer
static bool moveFiles(Pictures* p, strref to)
{
    string name = 0, from = 0, dest = 0;
    bool ret        = true;
    sqlite3_stmt* s = query(p->cache, "SELECT name FROM mine", "");
    while (row(s)) {
        textCol(&name, s, 0);
        folderPath(p, &from, p->folder, name);
        folderPath(p, &dest, to, name);
        if (fsExist(from) && !fsExist(dest))
            ret = makeParent(dest) && fsRename(from, dest) && ret;
    }
    sqlite3_finalize(s);
    folderPath(p, &from, p->folder, NULL);
    removeEmpty(from);
    strDestroy(&name);
    strDestroy(&from);
    strDestroy(&dest);
    return ret;
}

// Gives the folder the name of the computer. Nobody else does that, and until it's done, the list says
// where the files were before.
// @return Whether it is known where the files are
static bool settleFolder(Pictures* p)
{
    string base = 0, to = 0, from = 0, dest = 0;
    bool ret = true;
    folderName(p->self, &base);
    getMeta(p, &to, _S"moving");
    bool again = !strEmpty(to);
    if (strEmpty(p->folder) || (!again && strEq(base, p->base) && !hasToGo(p)))
        goto out;
    if (again)
        getMeta(p, &base, _S"movingbase");   // the next name, if there is one, has its turn after this

    folderPath(p, &from, p->folder, NULL);
    bool shared = isClaimed(p, p->folder);
    if (!again) {
        // only the case is different, so it isn't in its own way
        if (strEqi(base, p->folder) && !shared)
            strDup(&to, base);
        else
            freeFolder(p, &to, base);
        setMeta(p, _S"movingbase", base);
        setMeta(p, _S"moving", to);
    }
    folderPath(p, &dest, to, NULL);
    if (strEq(to, p->folder) || !fsIsDir(from)) {
        ret = true;
    } else if (shared || (fsExist(dest) && !strEqi(from, dest))) {
        ret = moveFiles(p, to);
    } else {
        ret = fsRename(from, dest);
        if (!ret) {
            // something has one of the files open. It's all still there, and tried again next time.
            setMeta(p, _S"moving", _S"");
            logFmt(Warn, _S"Backup: Can't rename ${string} yet", stvar(string, from));
            ret = true;
            goto out;
        }
    }
    if (ret) {
        logFmt(Info, _S"Backup: The screenshots of this computer are in ${string} now", stvar(string, dest));
        strDup(&p->folder, to);
        strDup(&p->base, base);
        setMeta(p, _S"folder", p->folder);
        setMeta(p, _S"base", p->base);
        setMeta(p, _S"moving", _S"");
        setDirty(p);
    }

out:
    strDestroy(&base);
    strDestroy(&to);
    strDestroy(&from);
    strDestroy(&dest);
    return ret;
}

/* ---------- From here ---------- */

static bool isPicture(strref name)
{
    return (strEndsWithi(name, _S".png") || strEndsWithi(name, _S".jpg") || strEndsWithi(name, _S".jpeg")) &&
        bkSafeName(name);
}

// Finds a name that nothing in a directory has, as for screenshots that are taken in the same second
static void freeName(string* out, strref dir, strref name)
{
    string base = 0, ext = 0, path = 0;
    pathGetExt(&ext, name);
    pathRemoveExt(&base, name);
    strDup(out, name);
    for (int32 i = 2;; i++) {
        pathJoin(&path, dir, *out);
        if (!fsExist(path))
            break;
        strFormat(out, _S"${string} ${int}.${string}", stvar(string, base), stvar(int32, i), stvar(string, ext));
    }
    strDestroy(&base);
    strDestroy(&ext);
    strDestroy(&path);
}

static bool addMine(Pictures* p, strref name, strref run, int64 size, strref hash)
{
    string next = 0;
    if (!done(query(p->cache,
                    "INSERT INTO mine (n, name, run, size, hash) VALUES (?, ?, ?, ?, ?)",
                    "issis",
                    p->next,
                    name,
                    run,
                    size,
                    hash)))
        return false;
    p->next++;
    strFromInt64(&next, p->next, 10);
    setMeta(p, _S"next", next);
    setDirty(p);
    strDestroy(&next);
    return true;
}

static void setHere(Pictures* p, strref path, int64 size, int64 time, strref hash, strref origin, int64 pass)
{
    done(query(p->cache,
               "INSERT OR REPLACE INTO here VALUES (?, ?, ?, ?, ?, ?)",
               "siissi",
               path,
               size,
               time,
               hash,
               origin,
               pass));
}

// All that is in others' lists: which computer has a picture
static void readHashes(Pictures* p, hashtable* out)
{
    Picture pic = { 0 };
    sa_string installs;
    htInit(out, string, string, 256);
    listOthers(p->self, &installs);
    foreach (sarray, idx, string, install, installs) {
        SSDNode* list = readList(p, install);
        int32 count   = list ? ssdCount(list, _S"files", false) : 0;
        for (int32 i = 0; i < count; i++) {
            if (readLine(list, i, &pic))
                htInsert(out, string, pic.hash, string, install);
        }
        objRelease(&list);
    }
    saDestroy(&installs);
    pictureDestroy(&pic);
}

// Puts a picture in the folder of this computer, unless it or another computer has it there already
static bool sendOne(Pictures* p, strref path, strref rel, strref name, const RunRef* run, hashtable* others, int64 pass)
{
    string hash = 0, origin = 0, dir = 0, dest = 0, sent = 0;
    Buffer data = NULL;
    int64 time  = 0;
    bool ret    = false;
    if (!bkHashFile(&hash, &data, path, &time) || !data) {
        logFmt(Warn, _S"Backup: Can't read ${string}", stvar(strref, path));
        goto out;
    }

    if (!*others)
        readHashes(p, others);
    sqlite3_stmt* s = query(p->cache, "SELECT 1 FROM mine WHERE hash = ?", "s", hash);
    bool have       = row(s);
    sqlite3_finalize(s);
    if (!have && !htFind(*others, string, hash, string, &origin)) {
        if (strEmpty(p->folder)) {
            folderName(p->self, &p->base);
            freeFolder(p, &p->folder, p->base);
            setMeta(p, _S"folder", p->folder);
            setMeta(p, _S"base", p->base);
        }
        if (run)
            strNConcat(&dir, p->folder, _S"/", run->folder);
        else
            strDup(&dir, p->folder);
        folderPath(p, &dest, dir, NULL);
        freeName(&sent, dest, name);
        pathJoin(&dest, dest, sent);
        PackFile file = { .name = sent, .data = data, .time = time };
        if (!makeParent(dest) || !bkPutFile(dest, &file))
            goto out;
        if (run)
            strNConcat(&sent, run->folder, _S"/", sent);
        if (!addMine(p, sent, run ? run->uid : _S"", (int64)bufLen(data), hash))
            goto out;
    }
    setHere(p, rel, (int64)bufLen(data), time, hash, origin, pass);
    ret = true;

out:
    bufDestroy(&data);
    strDestroy(&hash);
    strDestroy(&origin);
    strDestroy(&dir);
    strDestroy(&dest);
    strDestroy(&sent);
    return ret;
}

// @param rel The directory, from the one of Subspace
static void sendFolder(Pictures* p, strref rel, const RunRef* run, hashtable* others, int64 pass)
{
    string dir = 0, path = 0, relpath = 0;
    FSSearchIter iter;
    strConcat(&dir, p->self->ss->basedir, rel);
    if (!fsIsDir(dir))
        goto out;
    if (fsSearchInit(&iter, dir, NULL, true)) {
        while (fsSearchValid(&iter) && !p->stopped) {
            if (iter.type == FS_File && isPicture(iter.name) && iter.stat.size <= MAX_HASHED) {
                pathJoin(&path, dir, iter.name);
                strNConcat(&relpath, rel, _S"/", iter.name);
                sqlite3_stmt* s = query(p->cache,
                                        "SELECT 1 FROM here WHERE path = ? AND size = ? AND time = ?",
                                        "sii",
                                        relpath,
                                        (int64)iter.stat.size,
                                        iter.stat.modified);
                bool known      = row(s);
                sqlite3_finalize(s);
                if (known)
                    done(query(p->cache, "UPDATE here SET pass = ? WHERE path = ?", "is", pass, relpath));
                else if (bkOutOfTime(p->self))
                    p->stopped = true;
                else
                    sendOne(p, path, relpath, iter.name, run, others, pass);
            }
            fsSearchNext(&iter);
        }
    }
    fsSearchFinish(&iter);

out:
    strDestroy(&dir);
    strDestroy(&path);
    strDestroy(&relpath);
}

static void sendAll(Pictures* p)
{
    string rel = 0;
    int64 pass = clockWall();
    hashtable others = NULL;
    hashtable folders;
    sa_RunRef runs;
    bkListRuns(&runs, p->db);
    htInit(&folders, string, none, 512);
    sqlite3_exec(p->cache, "BEGIN", NULL, NULL, NULL);
    sendFolder(p, SCREENSHOTDIR_FILENAME, NULL, &others, pass);
    foreach (sarray, idx, RunRef, run, runs) {
        if (p->stopped)
            break;
        if (!bkSafeName(run.folder) || htHasKey(folders, string, run.folder))
            continue;
        htInsert(&folders, string, run.folder, none, NULL);
        strNConcat(&rel, RUNDIR_FILENAME, _S"/", run.folder);
        sendFolder(p, rel, &runs.a[idx], &others, pass);
    }
    // those that are gone don't have to be remembered
    if (!p->stopped) {
        done(query(p->cache, "DELETE FROM here WHERE pass <> ?", "i", pass));
        setMeta(p, _S"scanned", _S"1");
    }
    sqlite3_exec(p->cache, "COMMIT", NULL, NULL, NULL);
    bkListRunsDestroy(&runs);
    htDestroy(&folders);
    htDestroy(&others);
    strDestroy(&rel);
}

// Takes what somebody has deleted from the folder out of the list. It may also only not be there yet, as
// when the sync program was set up again.
static void pruneMine(Pictures* p)
{
    string name = 0, path = 0;
    int64 now = clockWall();
    sa_int64 there, gone, old;
    saInit(&there, int64, 8);
    saInit(&gone, int64, 8);
    saInit(&old, int64, 8);
    sqlite3_stmt* s = query(p->cache, "SELECT n, name, missing FROM mine", "");
    while (row(s)) {
        int64 n       = sqlite3_column_int64(s, 0);
        int64 missing = sqlite3_column_int64(s, 2);
        textCol(&name, s, 1);
        folderPath(p, &path, p->folder, name);
        if (fsExist(path)) {
            if (missing > 0)
                saPush(&there, int64, n);
        } else if (missing == 0) {
            saPush(&gone, int64, n);
        } else if (now - missing > MISSING_LIMIT) {
            saPush(&old, int64, n);
        }
    }
    sqlite3_finalize(s);
    foreach (sarray, tidx, int64, n1, there) {
        done(query(p->cache, "UPDATE mine SET missing = 0 WHERE n = ?", "i", n1));
    }
    foreach (sarray, gidx, int64, n2, gone) {
        done(query(p->cache, "UPDATE mine SET missing = ? WHERE n = ?", "ii", now, n2));
    }
    foreach (sarray, oidx, int64, n3, old) {
        done(query(p->cache, "DELETE FROM mine WHERE n = ?", "i", n3));
        setDirty(p);
    }
    saDestroy(&there);
    saDestroy(&gone);
    saDestroy(&old);
    strDestroy(&name);
    strDestroy(&path);
}

/* ---------- From others ---------- */

// Where a picture belongs here
// @param rel Receives the directory, from the one of Subspace
static int32 findPlace(Pictures* p, const Picture* pic, string* rel, string* name)
{
    string dir = 0, folder = 0;
    int32 ret   = TAKE_Never;
    int32 slash = strFind(pic->name, 0, _S"/");
    if (slash >= 0)
        strSubStr(&dir, pic->name, 0, slash);
    strSubStr(name, pic->name, slash + 1, strEnd);
    if (!isPicture(*name) || (slash >= 0 && !bkSafeName(dir)) || strEmpty(pic->run) != (slash < 0))
        goto out;

    ret = TAKE_Done;
    if (slash < 0) {
        strDup(rel, SCREENSHOTDIR_FILENAME);
    } else {
        // the run may have another folder here
        int64 runid = recordFind(p->db, pic->run);
        if (runid == 0)
            ret = TAKE_Wait;
        else if (!recordFolder(&folder, p->self->ss, runid, dir))
            ret = TAKE_Never;
        else
            strNConcat(rel, RUNDIR_FILENAME, _S"/", folder);
    }

out:
    strDestroy(&dir);
    strDestroy(&folder);
    return ret;
}

static int32 takeOne(Pictures* p, strref install, strref folder, const Picture* pic)
{
    string rel = 0, name = 0, path = 0, dest = 0, hash = 0;
    Buffer data = NULL;
    int64 time  = 0;
    FSStat stat = { 0 };
    int32 ret   = findPlace(p, pic, &rel, &name);
    if (ret != TAKE_Done)
        goto out;

    // it may be here already, under any name
    strConcat(&path, rel, _S"/");
    sqlite3_stmt* s = query(p->cache,
                            "SELECT 1 FROM here WHERE hash = ? AND substr(path, 1, ?) = ? COLLATE NOCASE",
                            "sis",
                            pic->hash,
                            (int64)strLen(path),
                            path);
    bool have       = row(s);
    sqlite3_finalize(s);
    if (have)
        goto out;

    folderPath(p, &path, folder, pic->name);
    ret = TAKE_Wait;
    if (fsStat(path, &stat) != FS_File || (int64)stat.size != pic->size)
        goto out;
    int64 begin = clockTimer();
    bool read   = bkHashFile(&hash, &data, path, &time);
    if (clockTimer() - begin > SLOW_READ)
        p->stopped = true;   // the folder is there, but the files in it are not
    if (!read || !data || !strEq(hash, pic->hash))
        goto out;

    strConcat(&dest, p->self->ss->basedir, rel);
    if (fsIsDir(dest) || fsCreateAll(dest)) {
        freeName(&name, dest, name);
        pathJoin(&dest, dest, name);
        PackFile file = { .name = name, .data = data, .time = time };
        if (bkPutFile(dest, &file) && fsStat(dest, &stat) == FS_File) {
            strNConcat(&path, rel, _S"/", name);
            setHere(p, path, (int64)stat.size, stat.modified, hash, install, 0);
            ret = TAKE_Done;
        }
    }

out:
    bufDestroy(&data);
    strDestroy(&rel);
    strDestroy(&name);
    strDestroy(&path);
    strDestroy(&dest);
    strDestroy(&hash);
    return ret;
}

static void takenPath(Backup* self, string* out, strref install, strref what)
{
    strNConcat(out, SETTING_TAKEN, self->install, _S"/", install, strEmpty(what) ? _S"" : _S"/", what);
}

// Continues in the list of another computer
// @return How many came
static int32 takeList(Pictures* p, strref install, SSDNode* list)
{
    string folder = 0, id = 0, was = 0, path = 0;
    int32 ret     = 0;
    Picture pic   = { 0 };
    SSDNode* sets = p->self->ss->settings;
    int64 now     = clockWall();
    hashtable waiting;
    ssdStringOut(list, _S"folder", &folder);
    ssdStringOut(list, _S"id", &id);
    takenPath(p->self, &path, install, _S"list");
    ssdStringOut(sets, path, &was);
    takenPath(p->self, &path, install, _S"upto");
    int64 upto = ssdVal(int64, sets, path, 0);
    if (!strEq(id, was)) {
        upto = 0;
        done(query(p->cache, "DELETE FROM waiting WHERE install = ?", "s", install));
        takenPath(p->self, &path, install, _S"list");
        ssdSet(sets, path, true, stvar(string, id));
    }

    htInit(&waiting, int64, int64, 16);
    sqlite3_stmt* s = query(p->cache, "SELECT n, since FROM waiting WHERE install = ?", "s", install);
    while (row(s)) htInsert(&waiting, int64, sqlite3_column_int64(s, 0), int64, sqlite3_column_int64(s, 1));
    sqlite3_finalize(s);
    // those that are taken from the list don't come anymore
    done(query(p->cache, "UPDATE waiting SET since = -since WHERE install = ? AND since > 0", "s", install));

    int32 count = bkSafeName(folder) ? ssdCount(list, _S"files", false) : 0;
    for (int32 i = 0; i < count; i++) {
        int64 since = now;
        if (!readLine(list, i, &pic))
            continue;
        bool waits = htFind(waiting, int64, pic.n, int64, &since);
        if (!waits && pic.n <= upto)
            continue;
        if (since < 0)
            since = -since;   // the program ended in the middle
        if (p->stopped || bkOutOfTime(p->self)) {
            p->stopped = true;
            if (waits)
                done(query(p->cache,
                           "UPDATE waiting SET since = ? WHERE install = ? AND n = ?",
                           "isi",
                           since,
                           install,
                           pic.n));
            continue;
        }
        int32 result = takeOne(p, install, folder, &pic);
        ret += result == TAKE_Done;
        if (result == TAKE_Wait && now - since < WAIT_LIMIT)
            done(query(p->cache, "INSERT OR REPLACE INTO waiting VALUES (?, ?, ?)", "sii", install, pic.n, since));
        upto = max(upto, pic.n);
    }
    done(query(p->cache, "DELETE FROM waiting WHERE install = ? AND since < 0", "s", install));
    takenPath(p->self, &path, install, _S"upto");
    ssdSet(sets, path, true, stvar(int64, upto));

    htDestroy(&waiting);
    pictureDestroy(&pic);
    strDestroy(&folder);
    strDestroy(&id);
    strDestroy(&was);
    strDestroy(&path);
    return ret;
}

static void takeAll(Pictures* p)
{
    string folder = 0;
    sa_string installs, gone;
    // it has to be known what is here already
    getMeta(p, &folder, _S"scanned");
    if (strEmpty(folder))
        return;
    listOthers(p->self, &installs);
    saInit(&gone, string, 1);
    sqlite3_stmt* s = query(p->cache, "SELECT install FROM lists", "");
    while (row(s)) {
        textCol(&folder, s, 0);
        if (saFind(installs, string, folder) < 0)
            saPush(&gone, string, folder);
    }
    sqlite3_finalize(s);
    foreach (sarray, gidx, string, old, gone) {
        done(query(p->cache, "DELETE FROM lists WHERE install = ?", "s", old));
    }
    saDestroy(&gone);

    foreach (sarray, idx, string, install, installs) {
        FSStat stat = { 0 };
        if (!statList(p->self, install, &stat) || (sameList(p, install, &stat) && !isWaiting(p, install)))
            continue;
        SSDNode* list = readList(p, install);
        if (!list)
            continue;   // it isn't complete
        ssdStringOut(list, _S"folder", &folder);
        int32 count = takeList(p, install, list);
        if (count > 0)
            logFmt(Info, _S"Backup: Took ${int} screenshots from ${string}", stvar(int32, count), stvar(string, folder));
        done(query(p->cache,
                   "INSERT OR REPLACE INTO lists VALUES (?, ?, ?, ?)",
                   "siis",
                   install,
                   p->stopped ? (int64)-1 : (int64)stat.size,
                   stat.modified,
                   folder));
        objRelease(&list);
        if (p->stopped)
            break;
    }
    saDestroy(&installs);
    strDestroy(&folder);
}

/* ---------- For the rest of the backups ---------- */

void syncPictures(Backup* self, sqlite3* db, bool give, bool take)
{
    Pictures p;
    FSStat stat;
    if (!backupSyncsWhat(self, SYNCWHAT_Pictures) || restorePlaying(self->ss) ||
        !openCache(&p, self, db))
        return;
    bool known = settleFolder(&p);
    // first what is here, as it may be the same as what comes
    if (give && known) {
        pruneMine(&p);
        sendAll(&p);
    }
    if (take && !p.stopped)
        takeAll(&p);
    if (!strEmpty(p.folder) && !statList(self, self->install, &stat))
        setDirty(&p);
    self->filesleft = self->filesleft || p.stopped || !known;
    closeCache(&p);
}

// The screenshots themselves stay where they are, under the name of that computer
void syncForgetPictures(Backup* self, strref install)
{
    string path = 0, name = 0;
    takenPath(self, &path, install, NULL);
    ssdRemove(self->ss->settings, path);
    strConcat(&path, self->root, _S"/computers");
    strConcat(&name, install, _S".files");
    bkDeleteFile(path, name);
    strDestroy(&path);
    strDestroy(&name);
}

static void measureFolder(strref dir, SyncSize* out)
{
    FSSearchIter iter;
    if (!fsIsDir(dir))
        return;
    if (fsSearchInit(&iter, dir, NULL, true)) {
        while (fsSearchValid(&iter)) {
            if (iter.type == FS_File && isPicture(iter.name)) {
                out->count++;
                out->bytes += iter.stat.size;
            }
            fsSearchNext(&iter);
        }
    }
    fsSearchFinish(&iter);
}

void syncMeasure(Backup* self, sqlite3* db)
{
    string dir = 0;
    SyncSize runfiles = { 0 }, pictures = { 0 };
    sa_RunRef runs;
    bkListRuns(&runs, db);
    strConcat(&dir, self->ss->basedir, SCREENSHOTDIR_FILENAME);
    measureFolder(dir, &pictures);
    foreach (sarray, idx, RunRef, run, runs) {
        syncMeasureRunFiles(self, &runs.a[idx], &runfiles);
        if (bkRunFolder(self, &dir, &runs.a[idx]))
            measureFolder(dir, &pictures);
    }
    bkListRunsDestroy(&runs);
    withWriteLock (&self->lock) {
        self->measured = true;
        self->runfiles = runfiles;
        self->pictures = pictures;
    }
    strDestroy(&dir);
}
