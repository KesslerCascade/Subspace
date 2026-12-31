#include "combatdb.h"
#include <cx/buffer/buffer.h>
#include <cx/format.h>
#include <cx/serialize/jsonout.h>
#include <cx/serialize/jsonparse.h>
#include <cx/serialize/sbstring.h>
#include <cx/ssdtree.h>
#include <zlib.h>
#include "db/database.h"
#include "run/logspec.h"

// Entries in a row that are from the same visit to a beacon
typedef struct CombatBlock {
    int64 savepoint;
    int64 sectorpoint;
    int32 seq;     // of the first entry
    int32 count;
    int32 fight;   // of the last entry that has one
    int64 time;    // of the first entry, without the microseconds
    int32 size;    // before it was compressed
    Buffer data;
} CombatBlock;
saDeclare(CombatBlock);
#define SType_CombatBlock                         CombatBlock*
#define STStorageType_CombatBlock                 CombatBlock
#define STypeArg_CombatBlock(type, val)           stgeneric(opaque, &(val))
#define STypeArgPtr_CombatBlock(type, val)        &stgeneric(opaque, (val))
#define STypeCheckedArg_CombatBlock(type, val)    stType(type), stArg(type, val)
#define STypeCheckedPtrArg_CombatBlock(type, val) stType(type), stArgPtr(type, val)

static void combatBlockDtor(stype st, stgeneric* g, uint32 flags)
{
    CombatBlock* block = (CombatBlock*)g->st_opaque;
    if (block->data)
        bufDestroy(&block->data);
}

static intptr combatBlockCmp(stype st, stgeneric g1, stgeneric g2, uint32 flags)
{
    CombatBlock* a = (CombatBlock*)g1.st_opaque;
    CombatBlock* b = (CombatBlock*)g2.st_opaque;
    if (a->savepoint != b->savepoint)
        return a->savepoint < b->savepoint ? -1 : 1;
    return a->seq < b->seq ? -1 : a->seq > b->seq;
}

static stDefine(CombatBlock) {
    .id    = stTypeId(opaque),
    .size  = sizeof(CombatBlock),
    .flags = stFlag(PassPtr),
    .ops   = { .dtor = combatBlockDtor, .cmp = combatBlockCmp }
};

// ---- Packing ----------------

typedef struct PackKind {
    LogEntSpec* spec;
    string params[LOG_MAX_PARAMS];
} PackKind;

// The JSON of a block that is being made
typedef struct Packer {
    CombatBlock block;
    PackKind kinds[64];
    int32 nkinds;
    string kind, time, gametime, fight;
    int64 lasttime, lastgametime;
} Packer;

static void addValue(string* out, strref val)
{
    if (!strEmpty(*out))
        strAppend(out, _S",");
    strAppend(out, val);
}

static void addInt(string* out, int64 val)
{
    string temp = 0;
    strFromInt64(&temp, val, 10);
    addValue(out, temp);
    strDestroy(&temp);
}

static void addParam(string* out, LogParamEnum type, stvar val)
{
    if (stvarIs(&val, none)) {
        addValue(out, _S"null");
    } else if (type == LP_STRING) {
        string text = 0, temp = 0;
        stConvert(string, &text, stvar, val);
        strDup(&temp, _S"\"");
        jsonStrEscape(&temp, text, 0);
        strAppend(&temp, _S"\"");
        addValue(out, temp);
        strDestroy(&temp);
        strDestroy(&text);
    } else {
        int64 num = 0;
        stConvert(int64, &num, stvar, val);
        addInt(out, num);
    }
}

static void addMember(string* out, strref name, strref values)
{
    strNConcat(out,
               *out,
               strEmpty(*out) ? _S"{\"" : _S",\"",
               name,
               _S"\":[",
               values ? values : _S"",
               _S"]");
}

static bool compressBlock(CombatBlock* block, strref json)
{
    uLongf len  = compressBound(strLen(json));
    block->size = strLen(json);
    block->data = bufCreate(len);
    if (compress2(block->data->data,
                  &len,
                  (const Bytef*)strC(json),
                  block->size,
                  Z_DEFAULT_COMPRESSION) != Z_OK)
        return false;

    block->data->len = len;
    return true;
}

// Finishes a block, if there is one, and makes the packer ready for the next
static bool packEnd(Packer* pk, sa_CombatBlock* out)
{
    string json = 0, ids = 0, params = 0, columns = 0;
    bool ret = true;

    if (pk->block.count > 0) {
        for (int i = 0; i < pk->nkinds; i++) {
            strref id = (strref)pk->kinds[i].spec->id;
            strNConcat(&ids, ids, i == 0 ? _S"\"" : _S",\"", id, _S"\"");

            strClear(&columns);
            for (int j = 0; j < pk->kinds[i].spec->numParams; j++) {
                strNConcat(&columns,
                           columns,
                           j == 0 ? _S"[" : _S",[",
                           pk->kinds[i].params[j],
                           _S"]");
            }
            addMember(&params, id, columns);
        }

        addMember(&json, _S"kinds", ids);
        addMember(&json, _S"kind", pk->kind);
        addMember(&json, _S"time", pk->time);
        addMember(&json, _S"gametime", pk->gametime);
        addMember(&json, _S"fight", pk->fight);
        strNConcat(&json, json, _S",\"params\":", params, _S"}}");

        ret = compressBlock(&pk->block, json);
        if (ret)
            saPushC(out, CombatBlock, &pk->block);
        else
            stDestroy(CombatBlock, &pk->block);
    }

    for (int i = 0; i < pk->nkinds; i++) {
        for (int j = 0; j < LOG_MAX_PARAMS; j++) {
            strDestroy(&pk->kinds[i].params[j]);
        }
    }
    strDestroy(&pk->kind);
    strDestroy(&pk->time);
    strDestroy(&pk->gametime);
    strDestroy(&pk->fight);
    memset(pk, 0, sizeof(Packer));

    strDestroy(&json);
    strDestroy(&ids);
    strDestroy(&params);
    strDestroy(&columns);
    return ret;
}

static bool packAdd(Packer* pk, int32 seq, const LogRow* row)
{
    int32 kind = 0;
    while (kind < pk->nkinds && pk->kinds[kind].spec != row->spec) kind++;
    if (kind == pk->nkinds) {
        if (kind == sizeof(pk->kinds) / sizeof(pk->kinds[0]))
            return false;
        pk->kinds[kind].spec = row->spec;
        pk->nkinds++;
    }

    // files have these in milliseconds, too
    int64 time     = row->time / 1000;
    int64 gametime = (int64)(row->gametime * 1000 + 0.5);
    if (pk->block.count == 0) {
        pk->block.savepoint   = row->savepoint;
        pk->block.sectorpoint = row->sectorpoint;
        pk->block.seq         = seq;
        pk->block.time        = time * 1000;
        pk->lasttime          = time;
    }
    pk->block.count++;
    pk->block.fight = max(pk->block.fight, row->fight);

    addInt(&pk->kind, kind);
    addInt(&pk->time, time - pk->lasttime);
    addInt(&pk->gametime, gametime - pk->lastgametime);
    addInt(&pk->fight, row->fight);
    pk->lasttime     = time;
    pk->lastgametime = gametime;

    for (int i = 0; i < row->spec->numParams; i++) {
        addParam(&pk->kinds[kind].params[i], row->spec->paramTypes[i], row->params[i]);
    }
    return true;
}

// Makes blocks out of the entries that aren't packed yet
static bool packRows(sa_CombatBlock* out, Subspace* ss, int64 runid, int64 before)
{
    bool ret     = false;
    int32 next   = 0;
    DbStmt* stmt = dbPrepare(
        ss->db,
        _S"SELECT seq, savepoint, sectorpoint, time, gametime, fight, id, param1, param2, param3, "
        "param4, param5, param6, param7, param8 FROM combatlog_current WHERE runid = ?1 AND "
        "(?2 < 0 OR savepoint < ?2) ORDER BY seq");
    if (!stmt)
        return false;

    dbstmtBind(stmt, 1, stvar(int64, runid));
    dbstmtBind(stmt, 2, stvar(int64, before));

    Packer* pk = xaAllocStruct(Packer, XA_Zero);
    while ((ret = dbstmtExec(stmt)) && saSize(stmt->row) > 0) {
        stvar* cols = stmt->row.a;
        LogRow row  = { .params = &cols[7] };
        int32 seq   = 0;
        string id   = 0;

        stConvert(int32, &seq, stvar, cols[0]);
        stConvert(int64, &row.savepoint, stvar, cols[1]);
        stConvert(int64, &row.sectorpoint, stvar, cols[2]);
        stConvert(int64, &row.time, stvar, cols[3]);
        stConvert(float64, &row.gametime, stvar, cols[4]);
        stConvert(int32, &row.fight, stvar, cols[5]);
        stConvert(string, &id, stvar, cols[6]);
        row.spec = logSpecFind(id);
        strDestroy(&id);
        if (!row.spec || !row.spec->combat)
            continue;   // from a newer version; it stays where it is

        // the entries of a block have consecutive numbers
        if (pk->block.count > 0 &&
            (row.savepoint != pk->block.savepoint || row.sectorpoint != pk->block.sectorpoint ||
             seq != next) &&
            !packEnd(pk, out)) {
            ret = false;
            break;
        }
        if (!packAdd(pk, seq, &row)) {
            ret = false;
            break;
        }
        next = seq + 1;
    }
    ret &= packEnd(pk, out);

    xaFree(pk);
    objRelease(&stmt);
    return ret;
}

void combatdbPack(Subspace* ss, int64 runid, int64 before)
{
    sa_CombatBlock blocks;
    saInit(&blocks, CombatBlock, 4);

    if (!packRows(&blocks, ss, runid, before)) {
        logFmt(Error, _S"Failed to pack the combat log of run ${int}", stvar(int64, runid));
        saClear(&blocks);
    }

    for (int i = 0; i < saSize(blocks); i++) {
        CombatBlock* block = &blocks.a[i];
        // a trigger deletes the entries that are in it
        DbStmt* stmt = dbPrepare(
            ss->db,
            _S"INSERT INTO combatlog (runid, savepoint, sectorpoint, seq, count, fight, time, size, "
            "data) VALUES (?, ?, ?, ?, ?, ?, ?, ?, ?)");
        if (!stmt)
            break;

        dbstmtBind(stmt, 1, stvar(int64, runid));
        dbstmtBind(stmt, 2, stvar(int64, block->savepoint));
        dbstmtBind(stmt, 3, stvar(int64, block->sectorpoint));
        dbstmtBind(stmt, 4, stvar(int32, block->seq));
        dbstmtBind(stmt, 5, stvar(int32, block->count));
        dbstmtBind(stmt, 6, stvar(int32, block->fight));
        dbstmtBind(stmt, 7, stvar(int64, block->time));
        dbstmtBind(stmt, 8, stvar(int32, block->size));
        dbstmtBind(stmt, 9, stvar(buffer, block->data));
        if (!dbstmtExec(stmt))
            logFmt(Error, _S"Failed to save the combat log of run ${int}", stvar(int64, runid));
        objRelease(&stmt);
    }

    saDestroy(&blocks);
}

void combatdbPackOthers(Subspace* ss, int64 runid)
{
    sa_int64 runs;
    saInit(&runs, int64, 1);

    DbStmt* stmt = dbPrepare(ss->db,
                             _S"SELECT DISTINCT runid FROM combatlog_current WHERE runid <> ?");
    if (stmt) {
        dbstmtBind(stmt, 1, stvar(int64, runid));
        while (dbstmtExec(stmt) && saSize(stmt->row) == 1) {
            int64 other = 0;
            stConvert(int64, &other, stvar, stmt->row.a[0]);
            saPush(&runs, int64, other);
        }
        objRelease(&stmt);
    }

    for (int i = 0; i < saSize(runs); i++) {
        combatdbPack(ss, runs.a[i], -1);
    }
    saDestroy(&runs);
}

void combatdbLast(_Out_ int32* seq, _Out_ int32* fight, Subspace* ss, int64 runid)
{
    *seq   = 0;
    *fight = 0;

    DbStmt* stmt = dbPrepare(
        ss->db,
        _S"SELECT ifnull(max(seq), 0), ifnull(max(fight), 0) FROM ("
        "SELECT seq, fight FROM combatlog_current WHERE runid = ?1 UNION ALL "
        "SELECT seq + count - 1, fight FROM combatlog WHERE runid = ?1)");
    if (stmt) {
        dbstmtBind(stmt, 1, stvar(int64, runid));
        if (dbstmtExec(stmt) && saSize(stmt->row) == 2) {
            stConvert(int32, seq, stvar, stmt->row.a[0]);
            stConvert(int32, fight, stvar, stmt->row.a[1]);
        }
        objRelease(&stmt);
    }
}

// ---- Reading ----------------

typedef struct ReadKind {
    LogEntSpec* spec;                    // NULL if this version doesn't know it
    int32 next;                          // entry of the arrays
    sa_stvar params[LOG_MAX_PARAMS];
} ReadKind;

typedef struct CombatReader {
    sa_CombatBlock blocks;
    int32 block;                         // the next one
    bool failed;

    // the one that is being read
    CombatBlock cur;                     // without the data
    int32 entry;                         // the next one
    int64 lasttime, lastgametime;
    sa_int64 kind, time, gametime, fight;
    ReadKind* kinds;
    int32 nkinds;

    stvar params[LOG_MAX_PARAMS];        // of the last entry; borrowed from the arrays
} CombatReader;

static void closeBlock(CombatReader* rd)
{
    for (int i = 0; i < rd->nkinds; i++) {
        for (int j = 0; j < LOG_MAX_PARAMS; j++) {
            saDestroy(&rd->kinds[i].params[j]);
        }
    }
    xaDestroy(&rd->kinds);
    rd->nkinds = 0;
    saDestroy(&rd->kind);
    saDestroy(&rd->fight);
    saDestroy(&rd->time);
    saDestroy(&rd->gametime);
    memset(&rd->cur, 0, sizeof(rd->cur));
    rd->entry = 0;
}

static SSDNode* parseBlock(const CombatBlock* block)
{
    SSDNode* ret = NULL;
    string json  = 0;
    uLongf len   = block->size;

    if (block->size <= 0 || !block->data)
        return NULL;

    uint8* buf = xaAlloc(len, XA_Opt);
    if (buf && uncompress(buf, &len, block->data->data, block->data->len) == Z_OK &&
        len == block->size) {
        memcpy(strBuffer(&json, len), buf, len);
        StreamBuffer* sb = sbufCreate(4096);
        if (sbufStrPRegisterPull(sb, json))
            ret = jsonParseTree(sb);
        sbufRelease(&sb);
    }

    xaFree(buf);
    strDestroy(&json);
    return ret;
}

static bool openBlock(CombatReader* rd, const CombatBlock* block)
{
    bool ret      = false;
    string path   = 0;
    SSDNode* tree = parseBlock(block);
    sa_string kinds;
    saInit(&kinds, string, 24);
    if (!tree)
        goto out;

    rd->cur          = *block;
    rd->cur.data     = NULL;
    rd->lasttime     = block->time / 1000;
    rd->lastgametime = 0;
    saInit(&rd->kind, int64, block->count);
    saInit(&rd->time, int64, block->count);
    saInit(&rd->gametime, int64, block->count);
    saInit(&rd->fight, int64, block->count);

    if (!ssdExportTypedArray(tree, _S"kinds", string, &kinds, true) ||
        !ssdExportTypedArray(tree, _S"kind", int64, &rd->kind, true) ||
        !ssdExportTypedArray(tree, _S"time", int64, &rd->time, true) ||
        !ssdExportTypedArray(tree, _S"gametime", int64, &rd->gametime, true) ||
        !ssdExportTypedArray(tree, _S"fight", int64, &rd->fight, true) ||
        saSize(rd->kind) != block->count || saSize(rd->time) != block->count ||
        saSize(rd->gametime) != block->count || saSize(rd->fight) != block->count)
        goto out;

    rd->nkinds = saSize(kinds);
    rd->kinds  = xaAlloc(rd->nkinds * sizeof(ReadKind), XA_Zero);
    for (int i = 0; i < rd->nkinds; i++) {
        rd->kinds[i].spec = logSpecFind(kinds.a[i]);
        if (!rd->kinds[i].spec)
            continue;
        for (int j = 0; j < rd->kinds[i].spec->numParams; j++) {
            // one that was added later isn't there
            strFormat(&path,
                      _S"params/${string}[${int}]",
                      stvar(string, kinds.a[i]),
                      stvar(int32, j));
            ssdExportArray(tree, path, &rd->kinds[i].params[j]);
        }
    }
    ret = true;

out:
    strDestroy(&path);
    saDestroy(&kinds);
    objRelease(&tree);
    return ret;
}

static bool loadBlocks(CombatReader* rd, Subspace* ss, int64 runid)
{
    bool ret     = false;
    DbStmt* stmt = dbPrepare(ss->db,
                             _S"SELECT savepoint, sectorpoint, seq, count, fight, time, size, data "
                             "FROM combatlog WHERE runid = ? ORDER BY seq");
    if (!stmt)
        return false;

    int32 current = saSize(rd->blocks);
    dbstmtBind(stmt, 1, stvar(int64, runid));
    while ((ret = dbstmtExec(stmt)) && saSize(stmt->row) > 0) {
        stvar* cols       = stmt->row.a;
        CombatBlock block = { 0 };
        stConvert(int64, &block.savepoint, stvar, cols[0]);
        stConvert(int64, &block.sectorpoint, stvar, cols[1]);
        stConvert(int32, &block.seq, stvar, cols[2]);
        stConvert(int32, &block.count, stvar, cols[3]);
        stConvert(int32, &block.fight, stvar, cols[4]);
        stConvert(int64, &block.time, stvar, cols[5]);
        stConvert(int32, &block.size, stvar, cols[6]);
        if (stvarIs(&cols[7], buffer))
            bufAppend(&block.data, cols[7].data.st_buffer);

        // Another thread may have packed the current entries since they were read
        for (int i = current - 1; i >= 0; i--) {
            CombatBlock* cur = &rd->blocks.a[i];
            if (cur->seq < block.seq + block.count && block.seq < cur->seq + cur->count) {
                saRemove(&rd->blocks, i);
                current--;
            }
        }
        saPushC(&rd->blocks, CombatBlock, &block);
    }
    objRelease(&stmt);
    return ret;
}

CombatReader* combatdbOpen(Subspace* ss, int64 runid)
{
    CombatReader* rd = xaAllocStruct(CombatReader, XA_Zero);
    saInit(&rd->blocks, CombatBlock, 128);

    // the current entries come first, so that none are missed if they get packed meanwhile
    rd->failed = !packRows(&rd->blocks, ss, runid, -1) || !loadBlocks(rd, ss, runid);
    // an older save may have been loaded
    saSort(&rd->blocks, false);
    return rd;
}

bool combatdbNext(CombatReader* rd, _Out_ LogRow* row)
{
    memset(row, 0, sizeof(LogRow));

    while (!rd->failed) {
        if (rd->entry >= rd->cur.count) {
            closeBlock(rd);
            if (rd->block >= saSize(rd->blocks))
                return false;
            if (!openBlock(rd, &rd->blocks.a[rd->block++]))
                break;
        }

        int32 i = rd->entry++;
        int64 kind = rd->kind.a[i];

        rd->lasttime += rd->time.a[i];
        rd->lastgametime += rd->gametime.a[i];
        if (kind < 0 || kind >= rd->nkinds)
            break;

        ReadKind* rk = &rd->kinds[kind];
        if (!rk->spec)
            continue;

        int32 n = rk->next++;
        for (int j = 0; j < LOG_MAX_PARAMS; j++) {
            rd->params[j] = n < saSize(rk->params[j]) ? rk->params[j].a[n] : stvNone;
        }

        *row = (LogRow){ .spec        = rk->spec,
                         .time        = rd->lasttime * 1000,
                         .sectorpoint = rd->cur.sectorpoint,
                         .savepoint   = rd->cur.savepoint,
                         .gametime    = rd->lastgametime / 1000.0,
                         .fight       = (int32)rd->fight.a[i],
                         .params      = rd->params };
        return true;
    }

    rd->failed = true;
    return false;
}

bool combatdbClose(_Inout_ CombatReader** rd)
{
    bool ret = !(*rd)->failed;
    closeBlock(*rd);
    saDestroy(&(*rd)->blocks);
    xaDestroy(rd);
    return ret;
}

// ---- Copying ----------------

static bool copyBefore(Subspace* ss, strref sql, int64 to, int64 from, int64 savepoint)
{
    DbStmt* stmt = dbPrepare(ss->db, sql);
    if (!stmt)
        return false;

    dbstmtBind(stmt, 1, stvar(int64, to));
    dbstmtBind(stmt, 2, stvar(int64, from));
    dbstmtBind(stmt, 3, stvar(int64, savepoint));
    bool ret = dbstmtExec(stmt);
    objRelease(&stmt);
    return ret;
}

bool combatdbCopy(Subspace* ss, int64 to, int64 from, int64 savepoint, int64 before)
{
    if (!copyBefore(ss,
                    _S"INSERT INTO combatlog (runid, savepoint, sectorpoint, seq, count, fight, time, "
                    "size, data) SELECT ?1, savepoint, sectorpoint, seq, count, fight, time, size, data "
                    "FROM combatlog WHERE runid = ?2 AND savepoint < ?3",
                    to,
                    from,
                    savepoint) ||
        !copyBefore(ss,
                    _S"INSERT INTO combatlog_current (runid, seq, savepoint, sectorpoint, fight, time, "
                    "gametime, id, param1, param2, param3, param4, param5, param6, param7, param8) "
                    "SELECT ?1, seq, savepoint, sectorpoint, fight, time, gametime, id, param1, param2, "
                    "param3, param4, param5, param6, param7, param8 "
                    "FROM combatlog_current WHERE runid = ?2 AND savepoint < ?3",
                    to,
                    from,
                    savepoint))
        return false;

    int32 seq, fight;
    combatdbLast(&seq, &fight, ss, to);

    // those of the last beacon have to be unpacked, to leave out what came later
    CombatReader* rd = combatdbOpen(ss, from);
    for (int i = saSize(rd->blocks) - 1; i >= 0; i--) {
        if (rd->blocks.a[i].savepoint != savepoint)
            saRemove(&rd->blocks, i);
    }

    bool ret = true;
    LogRow row;
    while (ret && combatdbNext(rd, &row)) {
        if (row.time > before)
            continue;

        DbStmt* stmt = dbPrepare(
            ss->db,
            _S"INSERT INTO combatlog_current (runid, seq, savepoint, sectorpoint, fight, time, "
            "gametime, id, param1, param2, param3, param4, param5, param6, param7, param8) "
            "VALUES (?, ?, ?, ?, ?, ?, ?, ?, ?, ?, ?, ?, ?, ?, ?, ?)");
        if (!stmt) {
            ret = false;
            break;
        }

        int col = 1;
        dbstmtBind(stmt, col++, stvar(int64, to));
        dbstmtBind(stmt, col++, stvar(int32, ++seq));
        dbstmtBind(stmt, col++, stvar(int64, row.savepoint));
        dbstmtBind(stmt, col++, stvar(int64, row.sectorpoint));
        dbstmtBind(stmt, col++, stvar(int32, row.fight));
        dbstmtBind(stmt, col++, stvar(int64, row.time));
        dbstmtBind(stmt, col++, stvar(float64, row.gametime));
        dbstmtBind(stmt, col++, stvar(strref, (strref)row.spec->id));
        for (int i = 0; i < row.spec->numParams; i++) {
            dbstmtBind(stmt, col++, row.params[i]);
        }
        ret = dbstmtExec(stmt);
        objRelease(&stmt);
    }
    return combatdbClose(&rd) && ret;
}
