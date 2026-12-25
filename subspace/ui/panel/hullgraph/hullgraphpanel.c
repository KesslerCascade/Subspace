// ==================== Auto-generated section begins ====================
// clang-format off
// Do not modify the contents of this section; any changes will be lost!
#include <cx/obj.h>
#include <cx/debug/assert.h>
#include <cx/obj/objstdif.h>
#include <cx/container.h>
#include <cx/string.h>
#include "ui/panel/hullgraph/hullgraphpanel.h"
// clang-format on
// ==================== Auto-generated section ends ======================
#include <cx/format.h>
#include "control/controlserver.h"
#include "run/hulltracker.h"
#include "run/runinfo.h"
#include "ui/subspaceui.h"
#include "ui/widget/colors.h"

// The series in the chart, in order. Repair is the first since it's in the background.
enum HullGraphSeries {
    HGS_Repair,
    HGS_Projectile,
    HGS_Missile,
    HGS_Beam,
    HGS_Asteroid,
    HGS_Solarflare,
    HGS_Asb,
    HGS_Systemdestroyed,
    HGS_Event,
    HGS_Other,
};

static const struct {
    const char* name;
    BarStyle style;
} hullseries[] = {
    { "damagesource_repair",          { CXUI_HEX(0x28c828), 90, false, false } },   // slightly wider
    { "damagesource_projectile",      { CXUI_HEX(0xc82828), 60, true, true } },
    { "damagesource_missile",         { CXUI_HEX(0xa0a0a0), 60, true, true } },
    { "damagesource_beam",            { CXUI_HEX(0x6464f0), 60, true, true } },
    { "damagesource_asteroid",        { CXUI_HEX(0x28c8c8), 60, true, true } },
    { "damagesource_solarflare",      { CXUI_HEX(0xc87878), 60, true, true } },
    { "damagesource_asb",             { CXUI_HEX(0xc828c8), 60, true, true } },
    { "damagesource_systemdestroyed", { CXUI_HEX(0xf07828), 60, true, true } },
    { "damagesource_event",           { CXUI_HEX(0xc8c800), 60, true, true } },
    { "damagesource_other",           { CXUI_HEX(0xffaaff), 60, true, true } },
};

_objfactory_guaranteed HullGraphPanel* HullGraphPanel_create(SubspaceUI* ui)
{
    HullGraphPanel* self;
    self = objInstCreate(HullGraphPanel);

    self->ss = ui->ss;
    self->ui = ui;
    strDup(&self->title, langGet(self->ss, _S"panel_hullgraph"));
    self->name = _S"hullgraph";

    objInstInit(self);
    return self;
}

_objinit_guaranteed bool HullGraphPanel_init(_In_ HullGraphPanel* self)
{
    // Autogen begins -----
    saInit(&self->sectoridx, int64, 1, SA_Sorted);
    return true;
    // Autogen ends -------
}

static void updateSector(HullGraphPanel* self, RunInfo* run, int64 sectorpoint)
{
    string temp = 0;

    spointFormat(&temp, sectorpoint);

    SectorInfo* sec = runinfoGetSector(run, sectorpoint);
    if (!sec)
        goto out;

    // see if there's a translation for the sector name abbreviation
    string skey = 0;
    strConcat(&skey, _S"sector_shortname_", sec->type);
    strref sname = langGetD(self->ss, skey, _S"");
    if (!strEmpty(sname)) {
        strDup(&temp, sname);
    }
    strDestroy(&skey);

    HullTracker* tracker = runinfoGetHull(run);
    if (tracker) {
        HullTotals total = { 0 };
        hulltrackerGetSector(tracker, sectorpoint, &total);

        int32 idx = saFind(self->sectoridx, int64, sectorpoint);
        if (idx < 0) {
            // new sector we haven't seen before, probably crystal
            idx = saPush(&self->sectoridx, int64, sectorpoint);
            barchartInsertCategory(self->chart, idx, NULL);
        }
        barchartSetCategory(self->chart, idx, temp);
        barchartSetValue(self->chart, HGS_Repair, idx, total.repair);
        barchartSetValue(self->chart, HGS_Projectile, idx, total.projectile);
        barchartSetValue(self->chart, HGS_Missile, idx, total.missile);
        barchartSetValue(self->chart, HGS_Beam, idx, total.beam);
        barchartSetValue(self->chart, HGS_Asteroid, idx, total.asteroid);
        barchartSetValue(self->chart, HGS_Solarflare, idx, total.solarflare);
        barchartSetValue(self->chart, HGS_Asb, idx, total.asb);
        barchartSetValue(self->chart, HGS_Systemdestroyed, idx, total.systemdestroyed);
        barchartSetValue(self->chart, HGS_Event, idx, total.event);
        barchartSetValue(self->chart, HGS_Other, idx, total.other);
        objRelease(&tracker);
    }

out:
    strDestroy(&temp);
    objRelease(&sec);
}

// Fills a new chart with what the loaded run has so far
static void loadRun(HullGraphPanel* self)
{
    RunInfo* run = subspaceRun(self->ss);
    if (!run)
        return;

    sa_int64 sectors;
    saInit(&sectors, int64, 8);
    runinfoListSectors(run, &sectors);

    hullgraphpanelClear(self);
    foreach (sarray, idx, int64, sectorpoint, sectors) {
        updateSector(self, run, sectorpoint);
    }

    saDestroy(&sectors);
    objRelease(&run);
}

void HullGraphPanel_onHullUpdate(_In_ HullGraphPanel* self, _In_opt_ strref event, stvlist* params)
{
    int64 savepoint = 0, sectorpoint = 0;
    bool replay = false;

    stvlNext(params, int64, &savepoint);
    stvlNext(params, int64, &sectorpoint);
    stvlNext(params, bool, &replay);

    RunInfo* run = subspaceRun(self->ss);
    if (!run)
        return;

    updateSector(self, run, sectorpoint);
    if (!replay)
        barchartRedraw(self->chart);

    objRelease(&run);
}

void HullGraphPanel_onHullReset(_In_ HullGraphPanel* self, _In_opt_ strref event, stvlist* params)
{
    hullgraphpanelClear(self);
    barchartRedraw(self->chart);
}

void HullGraphPanel_onHullRefresh(_In_ HullGraphPanel* self, _In_opt_ strref event, stvlist* params)
{
    barchartRedraw(self->chart);
}

extern bool Panel_make(_In_ Panel* self);   // parent
#define parent_make() Panel_make((Panel*)(self))
bool HullGraphPanel_make(_In_ HullGraphPanel* self)
{
    self->chart = barchartCreate(colorPanel, colorText, true);
    self->h     = objAcquire(CxUiWidget(self->chart->canvas));

    // get UI updates from the hull tracker
    ssuiListen(self->ui, self, HullGraphPanel_onHullUpdate, _S"Hull_Update");
    ssuiListen(self->ui, self, HullGraphPanel_onHullReset, _S"Hull_Reset");
    ssuiListen(self->ui, self, HullGraphPanel_onHullRefresh, _S"Hull_Refresh");

    loadRun(self);
    return parent_make();
}

void HullGraphPanel_clear(_In_ HullGraphPanel* self)
{
    string temp = 0;

    saClear(&self->sectoridx);
    barchartClear(self->chart);
    for (int i = 1; i <= 8; i++) {
        saPush(&self->sectoridx, int64, SPOINT(i, 0));
        strFromInt32(&temp, i, 10);
        barchartInsertCategory(self->chart, i - 1, temp);
    }
    for (int i = 0; i < sizeof(hullseries) / sizeof(hullseries[0]); i++) {
        barchartAddSeries(self->chart,
                          langGet(self->ss, (strref)hullseries[i].name),
                          hullseries[i].style);
    }

    strDestroy(&temp);
}

void HullGraphPanel_destroy(_In_ HullGraphPanel* self)
{
    // Autogen begins -----
    objRelease(&self->chart);
    saDestroy(&self->sectoridx);
    // Autogen ends -------
}

// Autogen begins -----
// clang-format off
#include "ui/panel/hullgraph/hullgraphpanel.auto.inc"
// clang-format on
// Autogen ends -------
