// ==================== Auto-generated section begins ====================
// clang-format off
// Do not modify the contents of this section; any changes will be lost!
#include <cx/obj.h>
#include <cx/debug/assert.h>
#include <cx/obj/objstdif.h>
#include <cx/container.h>
#include <cx/string.h>
#include "ui/panel/scrapgraph/scrapgraphpanel.h"
// clang-format on
// ==================== Auto-generated section ends ======================
#include <cx/format.h>
#include "control/controlserver.h"
#include "run/logrelay.h"
#include "run/runinfo.h"
#include "run/scraptracker.h"
#include "ui/panel/scrapgraph/scrapseries.h"
#include "ui/subspaceui.h"
#include "ui/widget/colors.h"

_objfactory_guaranteed ScrapGraphPanel* ScrapGraphPanel_create(SubspaceUI* ui)
{
    ScrapGraphPanel* self;
    self = objInstCreate(ScrapGraphPanel);

    self->ss = ui->ss;
    self->ui = ui;
    strDup(&self->title, langGet(self->ss, _S"panel_scrapgraph"));
    self->name = _S"scrapgraph";

    objInstInit(self);
    return self;
}

_objinit_guaranteed bool ScrapGraphPanel_init(_In_ ScrapGraphPanel* self)
{
    // Autogen begins -----
    saInit(&self->sectoridx, int64, 1, SA_Sorted);
    return true;
    // Autogen ends -------
}

static void updateSector(ScrapGraphPanel* self, RunInfo* run, int64 sectorpoint)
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

    ScrapTracker* tracker = runinfoGetScrap(run);
    if (tracker) {
        ScrapTotals total = { 0 };
        scraptrackerGetSector(tracker, sectorpoint, &total);

        int32 idx = saFind(self->sectoridx, int64, sectorpoint);
        if (idx < 0) {
            // new sector we haven't seen before, probably crystal
            idx = saPush(&self->sectoridx, int64, sectorpoint);
            barchartInsertCategory(self->chart, idx, NULL);
        }
        barchartSetCategory(self->chart, idx, temp);
        barchartSetValue(self->chart, SGS_Rewards, idx, total.rewards);
        barchartSetValue(self->chart, SGS_Items, idx, total.dropvalue);
        objRelease(&tracker);
    }

out:
    strDestroy(&temp);
    objRelease(&sec);
}

// Fills a new chart with what the loaded run has so far
static void loadRun(ScrapGraphPanel* self)
{
    RunInfo* run = subspaceRun(self->ss);
    if (!run)
        return;

    sa_int64 sectors;
    saInit(&sectors, int64, 8);
    runinfoListSectors(run, &sectors);

    scrapgraphpanelClear(self);
    foreach (sarray, idx, int64, sectorpoint, sectors) {
        updateSector(self, run, sectorpoint);
    }

    saDestroy(&sectors);
    objRelease(&run);
}

void ScrapGraphPanel_onScrapUpdate(_In_ ScrapGraphPanel* self, _In_opt_ strref event,
                                   stvlist* params)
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

void ScrapGraphPanel_onScrapReset(_In_ ScrapGraphPanel* self, _In_opt_ strref event,
                                  stvlist* params)
{
    scrapgraphpanelClear(self);
    barchartRedraw(self->chart);
}

void ScrapGraphPanel_onScrapRefresh(_In_ ScrapGraphPanel* self, _In_opt_ strref event,
                                    stvlist* params)
{
    barchartRedraw(self->chart);
}

extern bool Panel_make(_In_ Panel* self);   // parent
#define parent_make() Panel_make((Panel*)(self))
bool ScrapGraphPanel_make(_In_ ScrapGraphPanel* self)
{
    self->chart = barchartCreate(colorPanel, colorText, 2);
    self->h     = objAcquire(CxUiWidget(self->chart->canvas));

    // get UI updates from the scrap tracker
    ssuiListen(self->ui, self, (uiNotifyCallback)ScrapGraphPanel_onScrapUpdate, _S"Scrap_Update");
    ssuiListen(self->ui, self, (uiNotifyCallback)ScrapGraphPanel_onScrapReset, _S"Scrap_Reset");
    ssuiListen(self->ui, self, (uiNotifyCallback)ScrapGraphPanel_onScrapRefresh, _S"Scrap_Refresh");

    loadRun(self);
    return parent_make();
}

extern bool Panel_update(_In_ Panel* self);   // parent
#define parent_update() Panel_update((Panel*)(self))
bool ScrapGraphPanel_update(_In_ ScrapGraphPanel* self)
{
    if (self->chart) {
        for (int i = 0; i < SGS_Count; i++)
            barchartSetStyle(self->chart, i, scrapSeriesStyle(self->ss, i, false));
        barchartRedraw(self->chart);
    }
    return parent_update();
}

void ScrapGraphPanel_clear(_In_ ScrapGraphPanel* self)
{
    string temp = 0;

    saClear(&self->sectoridx);
    barchartClear(self->chart);
    for (int i = 1; i <= 8; i++) {
        saPush(&self->sectoridx, int64, SPOINT(i, 0));
        strFromInt32(&temp, i, 10);
        barchartInsertCategory(self->chart, i - 1, temp);
    }

    for (int i = 0; i < SGS_Count; i++) {
        barchartAddSeries(self->chart,
                          langGet(self->ss, (strref)scrapSeries[i].name),
                          scrapSeriesStyle(self->ss, i, false));
    }

    strDestroy(&temp);
}

void ScrapGraphPanel_destroy(_In_ ScrapGraphPanel* self)
{
    // Autogen begins -----
    objRelease(&self->chart);
    saDestroy(&self->sectoridx);
    // Autogen ends -------
}

// Autogen begins -----
// clang-format off
#include "ui/panel/scrapgraph/scrapgraphpanel.auto.inc"
// clang-format on
// Autogen ends -------
