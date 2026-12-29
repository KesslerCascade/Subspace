// ==================== Auto-generated section begins ====================
// clang-format off
// Do not modify the contents of this section; any changes will be lost!
#include <cx/obj.h>
#include <cx/debug/assert.h>
#include <cx/obj/objstdif.h>
#include <cx/container.h>
#include <cx/string.h>
#include "ui/panel/runsummary/summaryrow.h"
// clang-format on
// ==================== Auto-generated section ends ======================
#include <cx/format.h>
#include "gamedata/blueprint.h"
#include "gamedata/gamedata.h"
#include "run/runinfo.h"
#include "ui/panel/runsummary/summarytext.h"
#include "ui/subspaceui.h"
#include "ui/widget/colors.h"

#define MINUS _S"\xe2\x88\x92"

static const CxUiColor colorVictory   = CXUI_HEX(0x80ff80);
static const CxUiColor colorDefeat    = CXUI_HEX(0xff7878);
static const CxUiColor colorHullGood  = CXUI_HEX(0x7dff7d);
static const CxUiColor colorHullWorn  = CXUI_HEX(0xffe066);
static const CxUiColor colorHullBad   = CXUI_HEX(0xff8080);

static const struct {
    const char* image;
    const char* text;
    CxUiColor color;
} fates[] = {
    [SUMFATE_None]      = { NULL, NULL, CXUI_HEX(0xffffff) },
    [SUMFATE_Installed] = { "fate-installed", "summary_fate_installed", CXUI_HEX(0x64d264) },
    [SUMFATE_Cargo]     = { "fate-cargo", "summary_fate_cargo", CXUI_HEX(0x909090) },
    [SUMFATE_Sold]      = { "fate-sold", "summary_fate_sold", CXUI_HEX(0xffd34d) },
    [SUMFATE_Lost]      = { "fate-lost", "summary_fate_lost", CXUI_HEX(0xff7878) },
    [SUMFATE_Died]      = { "fate-died", "summary_fate_died", CXUI_HEX(0xff7878) },
    [SUMFATE_Dismissed] = { "fate-dismissed", "summary_fate_dismissed", CXUI_HEX(0xb8b8b8) },
};

_objfactory_guaranteed SummaryRow* SummaryRow_create(bool bar)
{
    SummaryRow* self;
    self = objInstCreate(SummaryRow);

    self->bar   = bar;
    self->color = colorText;

    objInstInit(self);
    return self;
}

void summaryFormatChange(string* out, int32 change)
{
    string num = 0;
    strFromInt32(&num, change < 0 ? -change : change, 10);
    strConcat(out, change > 0 ? _S"+" : change < 0 ? MINUS : _S"", num);
    strDestroy(&num);
}

CxUiColor summaryHullColor(int32 hull)
{
    return hull > 20 ? colorHullGood : hull > 10 ? colorHullWorn : colorHullBad;
}

static void tipLine(string* tip, strref line)
{
    if (!strEmpty(*tip))
        strAppend(tip, _S"\n");
    strAppend(tip, line);
}

static void tipNumber(Subspace* ss, string* tip, strref text, int32 num)
{
    string line = 0;
    strFormat(&line, langGet(ss, text), stvar(int32, num));
    tipLine(tip, line);
    strDestroy(&line);
}

static void tipResource(Subspace* ss, string* tip, strref text, SummaryResource* res)
{
    string line = 0, change = 0;
    summaryFormatChange(&change, res->end - res->start);
    strFormat(&line,
              langGet(ss, text),
              stvar(string, change),
              stvar(int32, res->gained),
              stvar(int32, res->used));
    tipLine(tip, line);
    strDestroy(&line);
    strDestroy(&change);
}

static void tipTotals(Subspace* ss, string* tip, SummaryTotals* tot, int32 beacons)
{
    string line = 0, change = 0;

    if (beacons > 0)
        tipNumber(ss, tip, _S"summary_tip_beacons", beacons);
    if (tot->havestores)
        tipNumber(ss, tip, _S"summary_tip_stores", tot->stores);

    summaryFormatChange(&change, tot->scrapcollected + tot->scrapsold - tot->scrapspent);
    strFormat(&line,
              langGet(ss, _S"summary_tip_scrap"),
              stvar(string, change),
              stvar(int32, tot->scrapcollected),
              stvar(int32, tot->scrapsold),
              stvar(int32, tot->scrapspent));
    tipLine(tip, line);

    if (tot->haveresources) {
        tipResource(ss, tip, _S"summary_tip_fuel", &tot->fuel);
        tipResource(ss, tip, _S"summary_tip_missiles", &tot->missiles);
        tipResource(ss, tip, _S"summary_tip_drones", &tot->drones);
    }
    if (tot->havehull) {
        strFormat(&line,
                  langGet(ss, _S"summary_tip_hull"),
                  stvar(int32, tot->hull),
                  stvar(int32, tot->hullmax),
                  stvar(int32, tot->damage),
                  stvar(int32, tot->repaired));
        tipLine(tip, line);
    }

    strDestroy(&line);
    strDestroy(&change);
}

_objfactory_guaranteed SummaryRow* SummaryRow_createSector(Subspace* ss, GameData* data, RunInfo* run,
                                                           SummarySector* sec)
{
    SummaryRow* self = SummaryRow_create(true);
    self->sectorpoint = sec->sectorpoint;
    self->totals      = sec->totals;
    self->beacons     = runinfoBeaconCount(run, sec->sectorpoint);
    spointFormat(&self->number, sec->sectorpoint);

    string type = 0, key = 0;
    strDup(&type, sec->type);
    if (strEmpty(type)) {
        // the log may start after the sector was entered
        SectorInfo* info = runinfoGetSector(run, sec->sectorpoint);
        if (info)
            strDup(&type, info->type);
        objRelease(&info);
    }

    if (strEmpty(type)) {
        strDup(&self->name, langGet(ss, _S"runinfo_sector_unknown"));
        strDup(&self->mediumname, self->name);
    } else {
        strConcat(&key, _S"sectorname_", type);
        strDup(&self->name, gamedataGetTextD(data, key, type));
        strConcat(&key, _S"sectorname_short_", type);
        strDup(&self->mediumname, gamedataGetTextD(data, key, self->name));
        strConcat(&key, _S"sector_shortname_", type);
    }
    strDup(&self->shortname, strEmpty(key) ? self->name : langGetD(ss, key, self->name));

    strFormat(&self->tip,
              langGet(ss, _S"runinfo_sector_format"),
              stvar(string, self->number),
              stvar(string, self->name));
    tipTotals(ss, &self->tip, &self->totals, self->beacons);

    strDestroy(&type);
    strDestroy(&key);
    return self;
}

// The title of an item, a system or a race in the game's language, or its internal name
static void blueprintTitle(GameData* data, Blueprint* bp, bool shorter, strref name, string* out)
{
    strref ret = NULL;
    if (bp && shorter)
        ret = gamedataGetTextD(data, bp->shortid, bp->shorttitle);
    if (bp && strEmpty(ret))
        ret = gamedataGetTextD(data, bp->titleid, bp->title);
    strDup(out, strEmpty(ret) ? name : ret);
}

// Those with long bars come first, and then the subsystems. The reactor has a place of its own.
static const char* upgradeOrder[] = { "shields", "engines",  "weapons",    "drones",    "oxygen",
                                      "medbay",  "clonebay", "cloaking",   "hacking",   "mind",
                                      "teleporter", "artillery", "pilot",  "sensors",   "doors",
                                      "battery" };

static int32 upgradeRank(strref name)
{
    int32 n = sizeof(upgradeOrder) / sizeof(upgradeOrder[0]);
    for (int32 i = 0; i < n; i++) {
        if (strEq(name, (strref)upgradeOrder[i]))
            return i;
    }
    return strEq(name, _S"reactor") ? n + 1 : n;
}

_objfactory_guaranteed UpgradeCell* UpgradeCell_create(_In_opt_ strref name)
{
    UpgradeCell* self;
    self = objInstCreate(UpgradeCell);

    strDup(&self->name, name);
    strLower(&self->name);   // the log has it capitalized

    objInstInit(self);
    return self;
}

// NULL if the sector had none
_objfactory_check SummaryRow* SummaryRow_createUpgrades(Subspace* ss, GameData* data,
                                                        SummarySector* sec)
{
    if (saSize(sec->upgrades) == 0)
        return NULL;

    SummaryRow* self = SummaryRow_create(false);
    string title = 0, line = 0;
    for (int32 rank = 0; rank <= upgradeRank(_S"reactor"); rank++) {
        foreach (sarray, idx, SummaryUpgrade*, u, sec->upgrades) {
            UpgradeCell* cell = upgradecellCreate(u->name);
            if (upgradeRank(cell->name) != rank) {
                objRelease(&cell);
                continue;
            }

            if (strEq(cell->name, _S"reactor")) {
                strDup(&title, langGet(ss, _S"summary_reactor"));
            } else {
                Blueprint* bp = gamedataGetBlueprint(data, _S"System", u->name);
                blueprintTitle(data, bp, false, u->name, &title);
                cell->max = max(bp ? bp->maxlevel : 0, u->to);
                objRelease(&bp);
            }
            cell->from = u->from;
            cell->to   = u->to;
            saPushC(&self->upgrades, object, &cell);

            strFormat(&line,
                      langGet(ss, u->cost > 0 ? _S"summary_tip_upgrade" : _S"summary_tip_upgrade_free"),
                      stvar(string, title),
                      stvar(int32, u->from),
                      stvar(int32, u->to),
                      stvar(int32, u->cost));
            tipLine(&self->tip, line);
        }
    }

    strDestroy(&title);
    strDestroy(&line);
    return self;
}

_objfactory_guaranteed SummaryRow* SummaryRow_createLine(Subspace* ss, GameData* data,
                                                         SummaryLine* line)
{
    SummaryRow* self= SummaryRow_create(false);
    Blueprint* bp   = NULL;
    string title    = 0;

    switch (line->kind) {
    case SUMMARY_Item:
        bp = gamedataGetBlueprint(data, line->type, line->name);
        blueprintTitle(data, bp, true, line->name, &self->name);
        blueprintTitle(data, bp, false, line->name, &title);
        if (strEq(line->type, _S"Augment"))
            self->image = _S"augment";
        else
            self->icontype = strEq(line->type, _S"Weapon") ? _S"Weapon" : _S"Drone";
        strDup(&self->iconname, line->name);
        break;
    case SUMMARY_System:
        bp = gamedataGetBlueprint(data, _S"System", line->name);
        blueprintTitle(data, bp, false, line->name, &title);
        strDup(&self->name, title);
        self->icontype = _S"System";
        strDup(&self->iconname, line->name);
        strLower(&self->iconname);   // the log has it capitalized
        break;
    case SUMMARY_Crew:
        bp = gamedataGetBlueprint(data, _S"Crew", line->type);
        blueprintTitle(data, bp, false, line->type, &title);
        strDup(&self->name, strEmpty(line->name) ? title : line->name);
        if (!strEmpty(line->name))
            strNConcat(&title, line->name, _S" (", title, _S")");
        self->icontype = _S"Crew";
        strDup(&self->iconname, line->type);
        break;
    case SUMMARY_Victory:
        strDup(&self->name, langGet(ss, _S"summary_victory"));
        self->image = _S"victory";
        self->color = colorVictory;
        break;
    case SUMMARY_Defeat:
        strDup(&self->name, langGet(ss, _S"summary_defeat"));
        self->image = _S"fate-lost";
        self->color = colorDefeat;
        break;
    }

    // there is room for one price only
    if (line->paid > 0)
        summaryFormatChange(&self->price, -line->paid);
    else if (line->soldfor > 0)
        summaryFormatChange(&self->price, line->soldfor);

    strDup(&self->tip, strEmpty(title) ? self->name : title);
    if (line->paid > 0)
        tipNumber(ss, &self->tip, _S"summary_tip_paid", line->paid);
    if (line->fate != SUMFATE_None) {
        string text = 0;
        if (line->fate >= SUMFATE_Sold)
            spointFormat(&self->fatesector, line->fatesector);
        self->fateimage = (strref)fates[line->fate].image;
        self->fatecolor = fates[line->fate].color;
        strFormat(&text,
                  langGet(ss, (strref)fates[line->fate].text),
                  stvar(string, self->fatesector));
        tipLine(&self->tip, text);
        strDestroy(&text);
    }
    if (line->bought) {
        // in place of the picture for what is still in use
        if (line->fate == SUMFATE_None || line->fate == SUMFATE_Installed)
            self->fateimage = _S"bought";
        else
            self->boughtimage = _S"bought";
    }
    if (line->soldfor > 0)
        tipNumber(ss, &self->tip, _S"summary_tip_soldfor", line->soldfor);

    strDestroy(&title);
    objRelease(&bp);
    return self;
}

void SummaryRow_destroy(_In_ SummaryRow* self)
{
    // Autogen begins -----
    strDestroy(&self->number);
    strDestroy(&self->name);
    strDestroy(&self->mediumname);
    strDestroy(&self->shortname);
    strDestroy(&self->tip);
    saDestroy(&self->upgrades);
    strDestroy(&self->iconname);
    strDestroy(&self->price);
    strDestroy(&self->fatesector);
    // Autogen ends -------
}

void UpgradeCell_destroy(_In_ UpgradeCell* self)
{
    // Autogen begins -----
    strDestroy(&self->name);
    // Autogen ends -------
}

_objinit_guaranteed bool SummaryRow_init(_In_ SummaryRow* self)
{
    // Autogen begins -----
    saInit(&self->upgrades, object, 1);
    return true;
    // Autogen ends -------
}

// Autogen begins -----
// clang-format off
#include "ui/panel/runsummary/summaryrow.auto.inc"
// clang-format on
// Autogen ends -------
