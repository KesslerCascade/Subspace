#include "runedit.h"
#include <cx/string.h>
#include <cx/time.h>
#include "backup/backup.h"
#include "db/database.h"
#include "gamemgr/gameinst.h"
#include "run/runinfo.h"
#include "run/streak.h"
#include "ui/subspaceui.h"

// about what an entry takes that isn't packed yet
#define CURRENT_SIZE 64

int64 runeditActive(Subspace* ss)
{
    GameInst* inst = subspaceGame(ss);
    RunInfo* run   = inst ? ginstRun(inst) : NULL;
    int64 ret      = run ? run->runid : -1;
    objRelease(&run);
    objRelease(&inst);
    return ret;
}

static void refreshRun(Subspace* ss, RunInfo* run)
{
    if (!run || run->runid <= 0)
        return;

    DbStmt* stmt = dbPrepare(ss->db, _S"SELECT category, notes FROM runs WHERE runid = ?");
    if (!stmt)
        return;
    dbstmtBind(stmt, 1, stvar(int64, run->runid));
    if (dbstmtExec(stmt) && saSize(stmt->row) == 2) {
        withWriteLock (&run->lock) {
            stConvert(string, &run->category, stvar, stmt->row.a[0]);
            stConvert(string, &run->notes, stvar, stmt->row.a[1]);
            run->modified = clockWall();
        }
    }
    objRelease(&stmt);
}

void runeditRefresh(Subspace* ss)
{
    GameInst* inst  = subspaceGame(ss);
    RunInfo* active = inst ? ginstRun(inst) : NULL;
    RunInfo* shown  = subspaceRun(ss);

    refreshRun(ss, shown);
    if (active != shown)
        refreshRun(ss, active);
    ssuiUpdateMain(ss->ui, _S"gameinfo");
    ssuiUpdateMain(ss->ui, _S"notes");
    streakChanged(ss);

    objRelease(&shown);
    objRelease(&active);
    objRelease(&inst);
}

// ?1 is the run, ?2 the text, and ?3 the time. An edit gets a later time than the one before, even if that was
// on a computer whose clock is ahead.
static bool runSql(Subspace* ss, strref sql, int64 runid, strref text)
{
    DbStmt* stmt = dbPrepare(ss->db, sql);
    if (!stmt)
        return false;

    dbstmtBind(stmt, 1, stvar(int64, runid));
    if (text) {
        dbstmtBind(stmt, 2, stvar(strref, text));
        dbstmtBind(stmt, 3, stvar(int64, clockWall()));
    }
    bool ret = dbstmtExec(stmt);
    objRelease(&stmt);
    return ret;
}

static bool simpleSql(Subspace* ss, strref sql)
{
    DbStmt* stmt = dbPrepare(ss->db, sql);
    bool ret     = stmt && dbstmtExec(stmt);
    objRelease(&stmt);
    return ret;
}

// Runs statements for each of the runs, all or none of them
static bool editRuns(Subspace* ss, sa_int64 runids, const strref* sqls, int count, strref text)
{
    bool ret = false;
    withMutex (&ss->db->transaction) {
        if (simpleSql(ss, _S"BEGIN")) {
            ret = true;
            foreach (sarray, idx, int64, runid, runids) {
                for (int i = 0; ret && i < count; i++) ret = runSql(ss, sqls[i], runid, text);
            }
            ret = simpleSql(ss, ret ? _S"COMMIT" : _S"ROLLBACK") && ret;
        }
    }
    if (!ret)
        logStr(Error, _S"Could not change runs in the database");
    else
        backupRunsEdited(ss->backup);
    runeditRefresh(ss);
    return ret;
}

bool runeditSetCategory(Subspace* ss, sa_int64 runids, _In_opt_ strref category)
{
    strref sql = _S"UPDATE runs SET category = ?2, category_time = max(?3, category_time + 1) WHERE runid = ?1 AND category <> ?2";
    return editRuns(ss, runids, &sql, 1, category ? category : _S"");
}

bool runeditGetCategory(_Inout_ string* out, Subspace* ss, sa_int64 runids)
{
    bool ret     = true;
    string next  = 0;
    DbStmt* stmt = dbPrepare(ss->db, _S"SELECT category FROM runs WHERE runid = ?");
    strClear(out);
    if (!stmt)
        return false;

    foreach (sarray, idx, int64, runid, runids) {
        dbstmtBind(stmt, 1, stvar(int64, runid));
        strClear(&next);
        if (dbstmtExec(stmt) && saSize(stmt->row) == 1)
            stConvert(string, &next, stvar, stmt->row.a[0]);
        dbstmtReset(stmt);
        if (idx == 0)
            strDup(out, next);
        ret = ret && strEq(*out, next);
    }
    objRelease(&stmt);
    strDestroy(&next);
    if (!ret)
        strClear(out);
    return ret;
}

bool runeditSetNotes(Subspace* ss, int64 runid, _In_opt_ strref notes)
{
    strref sql = _S"UPDATE runs SET notes = ?2, notes_time = max(?3, notes_time + 1) WHERE runid = ?1 AND notes <> ?2";
    sa_int64 runids;
    saInit(&runids, int64, 1);
    saPush(&runids, int64, runid);
    bool ret = editRuns(ss, runids, &sql, 1, notes ? notes : _S"");
    saDestroy(&runids);
    return ret;
}

void runeditCombatSize(_Out_ int64* count, _Out_ int64* size, Subspace* ss, sa_int64 runids)
{
    *count       = 0;
    *size        = 0;
    DbStmt* stmt = dbPrepare(
        ss->db,
        _S"SELECT ifnull(sum(count), 0), ifnull(sum(length(data)), 0), "
          "(SELECT count(*) FROM combatlog_current WHERE runid = ?1) FROM combatlog WHERE runid = ?1");
    if (!stmt)
        return;

    foreach (sarray, idx, int64, runid, runids) {
        dbstmtBind(stmt, 1, stvar(int64, runid));
        if (dbstmtExec(stmt) && saSize(stmt->row) == 3) {
            int64 packed = 0, bytes = 0, current = 0;
            stConvert(int64, &packed, stvar, stmt->row.a[0]);
            stConvert(int64, &bytes, stvar, stmt->row.a[1]);
            stConvert(int64, &current, stvar, stmt->row.a[2]);
            *count += packed + current;
            *size += bytes + current * CURRENT_SIZE;
        }
        dbstmtReset(stmt);
    }
    objRelease(&stmt);
}

bool runeditDeleteCombat(Subspace* ss, sa_int64 runids)
{
    // It's noted how many there were, so that a backup that still has them isn't taken for the better one
    strref sqls[] = {
        _S"UPDATE runs SET combat_removed = combat_removed + "
          "(SELECT ifnull(sum(count), 0) FROM combatlog WHERE runid = ?1) + "
          "(SELECT count(*) FROM combatlog_current WHERE runid = ?1) WHERE runid = ?1",
        _S"DELETE FROM combatlog WHERE runid = ?1",
        _S"DELETE FROM combatlog_current WHERE runid = ?1",
    };
    return editRuns(ss, runids, sqls, 3, NULL);
}
