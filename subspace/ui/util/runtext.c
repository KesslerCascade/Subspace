#include "ui/util/runtext.h"

#include <cx/format.h>
#include "gamedata/gamedata.h"
#include "lang/lang.h"

void runTextShip(string* out, Subspace* ss, RunInfo* run)
{
    string key = 0;
    strConcat(&key, _S"ship_shortname_", run->shipType);
    strDup(out, langGetD(ss, key, run->shipType));
    strDestroy(&key);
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
