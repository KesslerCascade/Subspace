#include "logformat.h"
#include <cx/format.h>
#include <cx/serialize/jsonout.h>
#include <cx/time.h>
#include "run/logspec.h"
#include "util/pathfilter.h"

static strref shipNames[]       = { _S"Player", _S"Enemy" };
static strref resultNames[]     = { _S"Active", _S"Victory", _S"Defeat", _S"Abandoned" };
static strref difficultyNames[] = { _S"Easy", _S"Normal", _S"Hard" };

#define nameOf(names, idx) \
    ((idx) >= 0 && (idx) < sizeof(names) / sizeof(names[0]) ? names[idx] : NULL)

// ISO 8601, in UTC
static void addTime(string* out, int64 time)
{
    TimeParts p;
    string temp = 0;

    timeDecompose(&p, time);
    strFormat(&temp,
              _S"${0int(4)}-${0uint(2)}-${0uint(2)}T${0uint(2)}:${0uint(2)}:${0uint(2)}.${0uint(3)}Z",
              stvar(int32, p.year),
              stvar(uint8, p.month),
              stvar(uint8, p.day),
              stvar(uint8, p.hour),
              stvar(uint8, p.minute),
              stvar(uint8, p.second),
              stvar(uint32, p.usec / 1000));
    strAppend(out, temp);
    strDestroy(&temp);
}

static void addInt(string* out, int64 val)
{
    string temp = 0;
    strFromInt64(&temp, val, 10);
    strAppend(out, temp);
    strDestroy(&temp);
}

// Seconds, to the millisecond
static void addSeconds(string* out, float64 seconds)
{
    string temp = 0;
    int64 ms    = (int64)(seconds * 1000 + 0.5);
    strFormat(&temp, _S"${int}.${0int(3)}", stvar(int64, ms / 1000), stvar(int64, ms % 1000));
    strAppend(out, temp);
    strDestroy(&temp);
}

static void addPoint(string* out, int64 spoint)
{
    string temp = 0;
    spointFormat(&temp, spoint);
    strAppend(out, temp);
    strDestroy(&temp);
}

// Gets the text of a parameter
// @return true if it is a word, false for numbers and such
static bool paramText(string* out, LogParamEnum type, stvar val)
{
    int64 num = 0;

    if (type == LP_STRING) {
        if (!stConvert(string, out, stvar, val))
            strClear(out);
        return true;
    }

    stConvert(int64, &num, stvar, val);
    switch (type) {
    case LP_BOOL:
        strDup(out, num ? _S"true" : _S"false");
        return false;
    case LP_SHIP: {
        strref name = nameOf(shipNames, num);
        strDup(out, name ? name : _S"None");
        return true;
    }
    default:
        strFromInt64(out, num, 10);
        return false;
    }
}

void logCustomName(string* name, strref typed)
{
    string temp = 0;
    strDup(&temp, typed);
    // it is added according to the format
    if (strEndsWithi(temp, _S".jsonl"))
        strSubStrI(&temp, 0, -6);
    else if (strEndsWithi(temp, _S".csv"))
        strSubStrI(&temp, 0, -4);

    pathFilter(name, temp);
    if (strEmpty(*name))
        strDup(name, _S"live");
    strDestroy(&temp);
}

// ---- JSON ----------------

static void jsonKey(string* out, strref key)
{
    // the first one follows the bracket
    strNConcat(out, *out, strEndsWith(*out, _S"{") ? _S"\"" : _S",\"", key, _S"\":");
}

static void jsonString(string* out, strref key, strref val)
{
    jsonKey(out, key);
    if (val) {
        strAppend(out, _S"\"");
        jsonStrEscape(out, val, 0);
        strAppend(out, _S"\"");
    } else {
        strAppend(out, _S"null");
    }
}

static void jsonInt(string* out, strref key, int64 val)
{
    jsonKey(out, key);
    addInt(out, val);
}

static void jsonBool(string* out, strref key, bool val)
{
    jsonKey(out, key);
    strAppend(out, val ? _S"true" : _S"false");
}

static void jsonTime(string* out, strref key, int64 val)
{
    jsonKey(out, key);
    if (val > 0) {
        strAppend(out, _S"\"");
        addTime(out, val);
        strAppend(out, _S"\"");
    } else {
        strAppend(out, _S"null");
    }
}

static void jsonPoint(string* out, strref key, int64 val)
{
    jsonKey(out, key);
    strAppend(out, _S"\"");
    addPoint(out, val);
    strAppend(out, _S"\"");
}

void logRunJson(string* out, RunInfo* run, bool line)
{
    string obj = 0;
    strDup(&obj, _S"{");
    if (line) {
        jsonString(&obj, _S"id", _S"Run");
        jsonInt(&obj, _S"format", LOGFORMAT_VERSION);
    }

    withReadLock (&run->lock) {
        jsonInt(&obj, _S"run", run->runid);
        jsonString(&obj, _S"ship", run->shipType);
        jsonString(&obj, _S"name", run->shipName);
        jsonString(&obj, _S"difficulty", nameOf(difficultyNames, run->difficulty));
        jsonInt(&obj, _S"seed", run->seed);
        jsonBool(&obj, _S"stable", run->stableid != 0);
        if (run->ae >= 0)
            jsonBool(&obj, _S"ae", run->ae > 0);
        jsonString(&obj, _S"result", nameOf(resultNames, run->result));
        jsonTime(&obj, _S"start", run->startTime);
        jsonTime(&obj, _S"end", run->endTime);
        jsonPoint(&obj, _S"sector", run->sectorpoint);
        jsonPoint(&obj, _S"beacon", run->savepoint);
        jsonInt(&obj, _S"beacons", run->beaconsExplored);
        jsonInt(&obj, _S"ships", run->shipsDefeated);
        jsonInt(&obj, _S"scrap", run->scrapCollected);
        jsonInt(&obj, _S"crew", run->crewHired);
    }

    strNConcat(out, *out, obj, _S"}");
    strDestroy(&obj);
}

void logRowJson(string* out, const LogRow* row)
{
    string obj = 0, text = 0;
    strDup(&obj, _S"{");

    jsonTime(&obj, _S"time", row->time);
    jsonPoint(&obj, _S"sector", row->sectorpoint);
    jsonPoint(&obj, _S"beacon", row->savepoint);
    jsonKey(&obj, _S"gametime");
    addSeconds(&obj, row->gametime);
    jsonString(&obj, _S"log", row->spec->combat ? _S"Combat" : _S"Run");
    if (row->fight > 0)
        jsonInt(&obj, _S"fight", row->fight);
    jsonString(&obj, _S"id", (strref)row->spec->id);

    for (int i = 0; i < row->spec->numParams; i++) {
        strref name = (strref)row->spec->paramNames[i];
        // not every entry in old databases has all of them
        if (stvarIs(&row->params[i], none))
            continue;

        if (paramText(&text, row->spec->paramTypes[i], row->params[i])) {
            jsonString(&obj, name, text ? text : _S"");
        } else {
            jsonKey(&obj, name);
            strAppend(&obj, text);
        }
    }

    strNConcat(out, *out, obj, _S"}");
    strDestroy(&obj);
    strDestroy(&text);
}

// ---- CSV ----------------

void logCsvColumns(sa_string* columns, bool runlog, bool combat)
{
    int32 count;
    LogEntSpec** specs = logSpecList(&count);

    saClear(columns);
    for (int i = 0; i < count; i++) {
        if (!(specs[i]->combat ? combat : runlog))
            continue;
        for (int j = 0; j < specs[i]->numParams; j++) {
            strref name = (strref)specs[i]->paramNames[j];
            if (saFind(*columns, strref, name) == -1)
                saPush(columns, strref, name);
        }
    }
}

// RFC 4180
static void csvText(string* out, strref val)
{
    if (strFind(val, 0, _S",") == -1 && strFind(val, 0, _S"\"") == -1 &&
        strFind(val, 0, _S"\n") == -1 && strFind(val, 0, _S"\r") == -1) {
        strAppend(out, val);
        return;
    }

    sa_string parts = saInitNone;
    string quoted   = 0;
    strSplit(&parts, val, _S"\"", true);
    strJoin(&quoted, parts, _S"\"\"");
    strNConcat(out, *out, _S"\"", quoted, _S"\"");
    strDestroy(&quoted);
    saDestroy(&parts);
}

void logCsvStart(string* out, sa_string columns)
{
    strAppend(out, _S"\xEF\xBB\xBF" "time,sector,beacon,gametime,log,fight,id");
    for (int i = 0; i < saSize(columns); i++) strNConcat(out, *out, _S",", columns.a[i]);
    strAppend(out, _S"\r\n");
}

void logRowCsv(string* out, sa_string columns, const LogRow* row)
{
    string line = 0, text = 0;

    addTime(&line, row->time);
    strAppend(&line, _S",");
    addPoint(&line, row->sectorpoint);
    strAppend(&line, _S",");
    addPoint(&line, row->savepoint);
    strAppend(&line, _S",");
    addSeconds(&line, row->gametime);
    strAppend(&line, row->spec->combat ? _S",Combat," : _S",Run,");
    if (row->fight > 0)
        addInt(&line, row->fight);
    strNConcat(&line, line, _S",", (strref)row->spec->id);

    for (int i = 0; i < saSize(columns); i++) {
        strAppend(&line, _S",");
        for (int j = 0; j < row->spec->numParams; j++) {
            if (strEq(columns.a[i], (strref)row->spec->paramNames[j]) &&
                !stvarIs(&row->params[j], none)) {
                paramText(&text, row->spec->paramTypes[j], row->params[j]);
                csvText(&line, text);
                break;
            }
        }
    }

    strNConcat(out, *out, line, _S"\r\n");
    strDestroy(&line);
    strDestroy(&text);
}
