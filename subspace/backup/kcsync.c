#include <cx/log.h>
#include <cx/serialize/jsonout.h>
#include <sqlite3.h>
#include "backup/backup_private.h"
#include "db/database.h"
#include "run/streak.h"

// The state of the streak, and when it was started over, in kc/<installation>.json. They are in no run, so
// each computer writes all of them to a file of its own. Of each row, the one that was changed last counts.

static const struct {
    const char* section;
    const char* read;    // its name, two values, and the time of the change
    const char* write;   // the later one, or if they are the same age, the one that all computers choose
} kinds[] = {
    { "state",
      "SELECT name, val, '', changed FROM kc_state ORDER BY name",
      "INSERT INTO kc_state (name, val, changed) VALUES (?1, ?2, ?4) ON CONFLICT (name) DO UPDATE SET "
      "val = ?2, changed = ?4 WHERE changed < ?4 OR (changed = ?4 AND val < ?2)" },
    { "resets",
      "SELECT id, CAST(time AS TEXT), CAST(active AS TEXT), changed FROM kc_resets ORDER BY id",
      "INSERT INTO kc_resets (id, time, active, changed) VALUES (?1, CAST(?2 AS INT), CAST(?3 AS INT), ?4) "
      "ON CONFLICT (id) DO UPDATE SET active = CAST(?3 AS INT), changed = ?4 "
      "WHERE changed < ?4 OR (changed = ?4 AND active < CAST(?3 AS INT))" },
};
#define KINDS (sizeof(kinds) / sizeof(kinds[0]))

static void columnText(string* out, sqlite3_stmt* s, int col)
{
    const char* text = (const char*)sqlite3_column_text(s, col);
    strCopy(out, text ? (strref)text : _S"");
}

// Everything that is here
static SSDNode* readRows(sqlite3* db, int32* count)
{
    SSDNode* ret = ssdCreateHashtable();
    string name = 0, path = 0, val = 0;
    *count = 0;
    for (int i = 0; i < KINDS; i++) {
        sqlite3_stmt* s = NULL;
        if (sqlite3_prepare_v2(db, kinds[i].read, -1, &s, NULL) != SQLITE_OK)
            continue;
        while (sqlite3_step(s) == SQLITE_ROW) {
            static const char* const fields[] = { "/a", "/b" };
            columnText(&name, s, 0);
            for (int f = 0; f < 2; f++) {
                strNConcat(&path, (strref)kinds[i].section, _S"/", name, (strref)fields[f]);
                columnText(&val, s, f + 1);
                if (!strEmpty(val))
                    ssdSet(ret, path, true, stvar(string, val));
            }
            strNConcat(&path, (strref)kinds[i].section, _S"/", name, _S"/changed");
            ssdSet(ret, path, true, stvar(int64, sqlite3_column_int64(s, 3)));
            (*count)++;
        }
        sqlite3_finalize(s);
    }
    strDestroy(&name);
    strDestroy(&path);
    strDestroy(&val);
    return ret;
}

static void bindText(sqlite3_stmt* s, int col, strref text)
{
    sqlite3_bind_text(s, col, strEmpty(text) ? "" : strC(text), -1, SQLITE_TRANSIENT);
}

// Takes what is newer
// @return how many rows have changed
static int32 takeRows(sqlite3* db, SSDNode* tree)
{
    int32 ret  = 0;
    string val = 0, path = 0;
    for (int i = 0; i < KINDS; i++) {
        sqlite3_stmt* s  = NULL;
        SSDNode* section = ssdSubtree(tree, (strref)kinds[i].section, SSD_Create_None);
        if (!section)
            continue;

        // the rows can't be read while going through them
        sa_string names;
        saInit(&names, string, 8);
        foreach (ssd, iter, idx, key, val, section) {
            saPush(&names, strref, key);
        }
        if (sqlite3_prepare_v2(db, kinds[i].write, -1, &s, NULL) == SQLITE_OK) {
            foreach (sarray, nidx, string, name, names) {
                strConcat(&path, name, _S"/changed");
                int64 changed = ssdVal(int64, section, path, 0);
                if (changed <= 0)
                    continue;
                bindText(s, 1, name);
                strClear(&val);
                strConcat(&path, name, _S"/a");
                ssdStringOut(section, path, &val);
                bindText(s, 2, val);
                strClear(&val);
                strConcat(&path, name, _S"/b");
                ssdStringOut(section, path, &val);
                bindText(s, 3, val);
                sqlite3_bind_int64(s, 4, changed);
                if (sqlite3_step(s) == SQLITE_DONE)
                    ret += sqlite3_changes(db);
                sqlite3_reset(s);
            }
        }
        sqlite3_finalize(s);
        saDestroy(&names);
        objRelease(&section);
    }
    strDestroy(&val);
    strDestroy(&path);
    return ret;
}

void kcSync(Backup* self, bool take)
{
    string dir = 0, own = 0, path = 0, was = 0, is = 0;
    sqlite3* db = self->ss->db->db;
    int32 count = 0, changed = 0;
    SSDNode* rows;
    strConcat(&dir, self->root, _S"/kc");
    strConcat(&own, self->install, _S".json");

    withMutex (&self->ss->db->transaction) {
        rows = readRows(db, &count);
    }

    // A new installation takes what its folder has, as it does when the history is restored
    if (take || count == 0) {
        sa_string names;
        bkListFiles(&names, dir, _S"", _S".json");
        foreach (sarray, idx, string, name, names) {
            if (strEq(name, own) && count > 0)
                continue;
            pathJoin(&path, dir, name);
            SSDNode* tree = bkReadJson(path);
            if (tree) {
                withMutex (&self->ss->db->transaction) {
                    changed += takeRows(db, tree);
                }
            }
            objRelease(&tree);
        }
        saDestroy(&names);
        if (changed > 0) {
            objRelease(&rows);
            withMutex (&self->ss->db->transaction) {
                rows = readRows(db, &count);
            }
        }
    }

    if (count > 0) {
        pathJoin(&path, dir, own);
        SSDNode* old = bkReadJson(path);
        if (old)
            jsonTreeToString(&was, old, JSON_Pretty);
        jsonTreeToString(&is, rows, JSON_Pretty);
        if (!strEq(was, is) && !((fsIsDir(dir) || fsCreateAll(dir)) && bkWriteJson(path, rows)))
            logFmt(Warn, _S"Backup: Can't write ${string}", stvar(string, path));
        objRelease(&old);
    }

    if (changed > 0 && !bkStopping(self))
        streakChanged(self->ss);
    objRelease(&rows);
    strDestroy(&dir);
    strDestroy(&own);
    strDestroy(&path);
    strDestroy(&was);
    strDestroy(&is);
}

void kcForget(Backup* self, strref install)
{
    string dir = 0, name = 0;
    strConcat(&dir, self->root, _S"/kc");
    strConcat(&name, install, _S".json");
    bkDeleteFile(dir, name);
    strDestroy(&dir);
    strDestroy(&name);
}
