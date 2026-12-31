#include "ui/util/runtext.h"

#include <cx/format.h>
#include "gamedata/gamedata.h"
#include "lang/lang.h"

strref runTextShipOf(Subspace* ss, strref shiptype)
{
    string key = 0;
    strConcat(&key, _S"ship_shortname_", shiptype);
    strref ret = langGetD(ss, key, shiptype);
    strDestroy(&key);
    return ret;
}

void runTextShip(string* out, Subspace* ss, RunInfo* run)
{
    strDup(out, runTextShipOf(ss, run->shipType));
}

void runTextSector(string* out, Subspace* ss, GameData* data, RunInfo* run)
{
    if (saSize(run->sectors) == 0) {
        strDup(out, langGet(ss, _S"runinfo_sector_unknown"));
        return;
    }

    string number = 0, key = 0;
    SectorInfo* last = run->sectors.a[saSize(run->sectors) - 1];
    spointFormat(&number, last->sectorpoint);
    strConcat(&key, _S"sectorname_", last->type);
    strFormat(out,
              langGet(ss, _S"runinfo_sector_format"),
              stvar(strref, number),
              stvar(strref, gamedataGetTextD(data, key, last->type)));
    strDestroy(&number);
    strDestroy(&key);
}

strref runTextDifficulty(Subspace* ss, RunInfo* run)
{
    switch (run->difficulty) {
    case 0:
        return langGet(ss, _S"difficulty_easy");
    case 1:
        return langGet(ss, _S"difficulty_normal");
    case 2:
        return langGet(ss, _S"difficulty_hard");
    }
    return langGet(ss, _S"difficulty_unknown");
}

void runTextSeed(string* out, Subspace* ss, RunInfo* run)
{
    string seed = 0;
    seedFormat(&seed, run->seed, run->stableid != 0);
    strFormat(out, langGet(ss, _S"runinfo_seed_format"), stvar(string, seed));
    if (run->stableid != 0 && run->ae >= 0)
        strNConcat(out, *out, _S", ", langGet(ss, run->ae ? _S"runinfo_ae" : _S"runinfo_no_ae"));
    strDestroy(&seed);
}

strref runTextResult(Subspace* ss, RunInfo* run)
{
    switch (run->result) {
    case RUN_Victory:
        return langGet(ss, _S"runinfo_victory");
    case RUN_Defeat:
        return langGet(ss, _S"runinfo_defeat");
    case RUN_Abandoned:
        return langGet(ss, _S"runinfo_abandoned");
    default:
        return NULL;
    }
}

strref runTextResultInList(Subspace* ss, int32 result)
{
    switch (result) {
    case RUN_Victory:
        return langGet(ss, _S"runhistory_victory");
    case RUN_Defeat:
        return langGet(ss, _S"runhistory_defeat");
    case RUN_Abandoned:
        return langGet(ss, _S"runhistory_abandoned");
    default:
        return NULL;
    }
}

void runTextTime(string* out, Subspace* ss, int64 time)
{
    TimeParts p;
    string day = 0;
    timeDecompose(&p, toLocalTime(time));
    strFormat(&day, _S"weekday_short${int}", stvar(int32, p.wday));
    strFormat(out,
              _S"${string} ${int}-${0int(2)}-${0int(2)} ${0int(2)}:${0int(2)}",
              stvar(strref, langGet(ss, day)),
              stvar(int32, p.year),
              stvar(int32, p.month),
              stvar(int32, p.day),
              stvar(int32, p.hour),
              stvar(int32, p.minute));
    strDestroy(&day);
}
