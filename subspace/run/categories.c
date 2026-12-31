#include "categories.h"
#include <cx/time.h>
#include "backup/backup.h"
#include "db/database.h"
#include "feature/featureregistry.h"
#include "feature/runtracker/runtracker.h"
#include "run/runedit.h"
#include "ui/subspaceui.h"

// Those that the user has made go first, so that they are shown as they were typed
#define ALL_CATEGORIES                               \
    "(SELECT name, 0 AS other FROM categories "      \
    "UNION ALL SELECT DISTINCT category, 1 FROM runs WHERE category <> '')"

void categoriesList(_Out_ sa_string* out, Subspace* ss)
{
    saInit(out, string, 8);
    // the name is from the row with the lowest other
    DbStmt* stmt = dbPrepare(ss->db,
                             _S"SELECT name, min(other) FROM " ALL_CATEGORIES
                               " GROUP BY name COLLATE NOCASE ORDER BY name COLLATE NOCASE");
    while (stmt && dbstmtExec(stmt) && saSize(stmt->row) == 2) {
        string name = 0;
        stConvert(string, &name, stvar, stmt->row.a[0]);
        saPushC(out, string, &name);
    }
    objRelease(&stmt);
}

bool categoriesFind(_Inout_ string* out, Subspace* ss, _In_opt_ strref name)
{
    bool ret     = false;
    DbStmt* stmt = dbPrepare(ss->db,
                             _S"SELECT name FROM " ALL_CATEGORIES
                               " WHERE name = ? COLLATE NOCASE ORDER BY other LIMIT 1");
    if (!stmt)
        return false;
    dbstmtBind(stmt, 1, stvar(strref, name ? name : _S""));
    if (dbstmtExec(stmt) && saSize(stmt->row) == 1)
        ret = stConvert(string, out, stvar, stmt->row.a[0]);
    objRelease(&stmt);
    return ret;
}

int32 categoriesCount(Subspace* ss, _In_opt_ strref name)
{
    int32 ret    = 0;
    DbStmt* stmt = dbPrepare(ss->db,
                             _S"SELECT count(*) FROM runs WHERE category = ? COLLATE NOCASE");
    if (!stmt)
        return 0;
    dbstmtBind(stmt, 1, stvar(strref, name ? name : _S""));
    if (dbstmtExec(stmt) && saSize(stmt->row) == 1)
        stConvert(int32, &ret, stvar, stmt->row.a[0]);
    objRelease(&stmt);
    return ret;
}

bool categoriesClean(_Inout_ string* name)
{
    // what is pasted can have more than letters
    sa_string words;
    saInit(&words, string, 4);
    strSplitAny(&words, *name, _S" \t\r\n", false);
    strJoin(name, words, _S" ");
    saDestroy(&words);
    return !strEmpty(*name);
}

static bool runSql(Subspace* ss, strref sql, strref first, strref second)
{
    DbStmt* stmt = dbPrepare(ss->db, sql);
    if (!stmt)
        return false;
    if (first)
        dbstmtBind(stmt, 1, stvar(strref, first));
    if (second) {
        dbstmtBind(stmt, 2, stvar(strref, second));
        dbstmtBind(stmt, 3, stvar(int64, clockWall()));
    }
    bool ret = dbstmtExec(stmt);
    objRelease(&stmt);
    return ret;
}

bool categoriesAdd(Subspace* ss, _In_opt_ strref name)
{
    return !strEmpty(name) &&
        runSql(ss, _S"INSERT OR IGNORE INTO categories (name) VALUES (?1)", name, NULL);
}

// Moves the runs of one to another
// @param to Empty for none
static bool replace(Subspace* ss, strref from, strref to)
{
    bool ret = false;
    withMutex (&ss->db->transaction) {
        if (runSql(ss, _S"BEGIN", NULL, NULL)) {
            ret = runSql(ss, _S"DELETE FROM categories WHERE name = ?1", from, NULL) &&
                (strEmpty(to) || categoriesAdd(ss, to)) &&
                runSql(ss,
                       _S"UPDATE runs SET category = ?2, category_time = max(?3, category_time + 1) "
                         "WHERE category = ?1 COLLATE NOCASE",
                       from,
                       to);
            ret = runSql(ss, ret ? _S"COMMIT" : _S"ROLLBACK", NULL, NULL) && ret;
        }
    }
    if (!ret)
        logFmt(Error, _S"Could not change the category ${string}", stvar(strref, from));
    else
        backupRunsEdited(ss->backup);

    string def = 0;
    categoriesDefault(&def, ss);
    if (ret && strEqi(def, from))
        categoriesSetDefault(ss, to);
    strDestroy(&def);
    runeditRefresh(ss);
    return ret;
}

bool categoriesRename(Subspace* ss, _In_opt_ strref from, _In_opt_ strref to)
{
    return !strEmpty(from) && !strEmpty(to) && replace(ss, from, to);
}

bool categoriesDelete(Subspace* ss, _In_opt_ strref name)
{
    return !strEmpty(name) && replace(ss, name, _S"");
}

void categoriesDefault(_Inout_ string* out, Subspace* ss)
{
    RunTracker* rt = fregGet(RunTracker, ss->freg);
    strClear(out);
    if (rt)
        ssdStringOut(rt->settings, _S"category", out);
}

void categoriesSetDefault(Subspace* ss, _In_opt_ strref name)
{
    RunTracker* rt = fregGet(RunTracker, ss->freg);
    if (rt)
        ssdSet(rt->settings, _S"category", true, stvar(strref, name ? name : _S""));
    ssuiUpdateSettings(ss->ui, _S"runtracker");
}
