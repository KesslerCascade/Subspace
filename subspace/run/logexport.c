#include "logexport.h"
#include <cx/format.h>
#include <cx/fs/file.h>
#include <cx/time.h>
#include "db/database.h"
#include "run/combatdb.h"
#include "run/logformat.h"
#include "run/logspec.h"

#define WRITE_SIZE 65536

// One of the two logs, read an entry at a time
typedef struct LogReader {
    DbStmt* stmt;            // for the run log
    CombatReader* combat;    // for the combat log
    LogRow row;              // the params belong to one of these
    int64 order;             // time to sort by, in milliseconds
    bool valid;              // there is an entry in row
    bool failed;
} LogReader;

static void readNext(LogReader* rd)
{
    rd->valid = false;
    if (rd->combat) {
        rd->valid = combatdbNext(rd->combat, &rd->row);
        rd->order = rd->row.time / 1000;
        return;
    }

    while (rd->stmt && !rd->valid) {
        if (!dbstmtExec(rd->stmt)) {
            rd->failed = true;
            return;
        }

        sa_stvar cols = rd->stmt->row;
        if (saSize(cols) == 0)
            return;   // that was the last

        string id = 0;
        stConvert(string, &id, stvar, cols.a[4]);
        rd->row.spec = logSpecFind(id);
        strDestroy(&id);
        if (!rd->row.spec || rd->row.spec->numParams > saSize(cols) - 5)
            continue;

        stConvert(int64, &rd->row.savepoint, stvar, cols.a[0]);
        stConvert(int64, &rd->row.sectorpoint, stvar, cols.a[1]);
        stConvert(int64, &rd->row.time, stvar, cols.a[2]);
        stConvert(float64, &rd->row.gametime, stvar, cols.a[3]);
        rd->row.params = &cols.a[5];

        // The combat log of a frame is sent at its end. What ended the run is logged earlier in the same
        // frame, but it comes last.
        rd->order = rd->row.time / 1000;
        if (rd->row.spec == &Log_Victory || rd->row.spec == &Log_Defeat)
            rd->order += 1000;
        rd->valid = true;
    }
}

static void openReader(LogReader* rd, Subspace* ss, int64 runid, strref sql)
{
    rd->stmt = dbPrepare(ss->db, sql);
    if (rd->stmt) {
        dbstmtBind(rd->stmt, 1, stvar(int64, runid));
        readNext(rd);
    } else {
        rd->failed = true;
    }
}

static bool isBefore(LogReader* a, LogReader* b)
{
    if (!a->valid || !b->valid)
        return a->valid;
    if (a->row.savepoint != b->row.savepoint)
        return a->row.savepoint < b->row.savepoint;
    return a->order <= b->order;
}

static bool writeOut(FSFile* file, string* buf)
{
    size_t len     = strLen(*buf);
    size_t written = 0;
    bool ret       = fsWriteString(file, *buf, &written) && written == len;
    strClear(buf);
    return ret;
}

int32 logExport(Subspace* ss, const LogExportDesc* desc, strref path)
{
    int32 count       = 0;
    bool ok           = false;
    FSFile* file      = NULL;
    string buf        = 0;
    sa_string columns = saInitNone;
    LogReader runlog  = { 0 };
    LogReader combat  = { 0 };

    RunInfo* run = runinfoCreate(ss);
    if (!runinfoLoadHistoric(run, desc->runid))
        goto out;

    if (desc->runlog)
        openReader(&runlog,
                   ss,
                   desc->runid,
                   _S"SELECT savepoint, sectorpoint, time, gametime, id, param1, param2, param3, "
                   "param4 FROM log WHERE runid = ? ORDER BY savepoint, time, rowid");
    if (desc->combat) {
        combat.combat = combatdbOpen(ss, desc->runid);
        readNext(&combat);
    }

    file = fsOpen(path, FS_Overwrite);
    if (!file)
        goto out;

    if (desc->csv) {
        saInit(&columns, string, 64);
        logCsvColumns(&columns, desc->runlog, desc->combat);
        logCsvStart(&buf, columns);
    } else {
        strFormat(&buf, _S"{\"format\":${int},\n\"run\":", stvar(int32, LOGFORMAT_VERSION));
        logRunJson(&buf, run, false);
        strAppend(&buf, _S",\n\"entries\":[");
    }

    while (runlog.valid || combat.valid) {
        LogReader* rd = isBefore(&runlog, &combat) ? &runlog : &combat;
        if (desc->csv) {
            logRowCsv(&buf, columns, &rd->row);
        } else {
            strAppend(&buf, count == 0 ? _S"\n" : _S",\n");
            logRowJson(&buf, &rd->row);
        }
        count++;
        readNext(rd);

        if (strLen(buf) > WRITE_SIZE && !writeOut(file, &buf))
            goto out;
    }

    if (!desc->csv)
        strAppend(&buf, _S"\n]}\n");
    ok = writeOut(file, &buf) && !runlog.failed;

out:
    if (combat.combat)
        ok &= combatdbClose(&combat.combat);
    if (file) {
        ok &= fileClose(&file);
        if (!ok)
            fsDelete(path);
    }
    objRelease(&runlog.stmt);
    objRelease(&run);
    saDestroy(&columns);
    strDestroy(&buf);
    return ok ? count : -1;
}
