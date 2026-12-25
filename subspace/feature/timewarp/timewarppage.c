// ==================== Auto-generated section begins ====================
// clang-format off
// Do not modify the contents of this section; any changes will be lost!
#include <cx/obj.h>
#include <cx/debug/assert.h>
#include <cx/obj/objstdif.h>
#include <cx/container.h>
#include <cx/string.h>
#include "feature/timewarp/timewarppage.h"
// clang-format on
// ==================== Auto-generated section ends ======================
#include <cx/format.h>
#include <math.h>
#include "feature/featureregistry.h"
#include "feature/timewarp/timewarp.h"
#include "ui/subspaceui.h"

static int npow2(int val)
{
    if (val <= 0)
        return 1;

    int ret = 2;
    for (int i = 1; i < val; i++) {
        ret <<= 1;
    }
    return ret;
}

static int nlog2(int val)
{
    if (val <= 1)
        return 0;
    int ret = 1;

    while (val > 2) {
        val >>= 1;
        ret++;
    }

    return ret;
}

_objfactory_guaranteed TimeWarpPage* TimeWarpPage_create(TimeWarp* feature, SubspaceUI* ui)
{
    TimeWarpPage* self;
    self = objInstCreate(TimeWarpPage);

    self->feature = feature;
    self->owner   = objGetWeak(SubspaceFeature, feature);
    self->ui      = ui;
    self->ss      = ui->ss;

    self->name = _S"timewarp";
    strDup(&self->title, langGet(self->ss, _S"feature_timewarp"));
    strDup(&self->imgname, _S"hourglass");

    objInstInit(self);
    return self;
}

static void setMaxWarpLabel(TimeWarpPage* self, int val)
{
    string text = 0;
    strFormat(&text, _S"${int}x", stvar(int32, npow2(val)));
    cxuiLabelSetText(self->maxwarpnum, text);
    strDestroy(&text);
}

static void setDoubleTapLabel(TimeWarpPage* self, int val)
{
    string text = 0;
    if (val == 0)
        strDup(&text, langGet(self->ss, _S"timewarp_doubletap_off"));
    else
        strFormat(&text, _S"${int}x", stvar(int32, npow2(val)));
    cxuiLabelSetText(self->doubletapnum, text);
    strDestroy(&text);
}

static CxUiResult onMaxWarp(stvlist* cvars, CxUiChangeEvent* ev)
{
    TimeWarpPage* self = stvlNextPtr(cvars);
    int val            = (int)round(cxuiSliderValue(self->maxwarp));

    ssdSet(self->feature->settings, _S"maxwarp", false, stvar(int32, npow2(val)));
    setMaxWarpLabel(self, val);
    featureSendSettingCur(self->feature, _S"maxwarp");
    return CXUI_Handled;
}

static CxUiResult onDoubleTap(stvlist* cvars, CxUiChangeEvent* ev)
{
    TimeWarpPage* self = stvlNextPtr(cvars);
    int val            = (int)round(cxuiSliderValue(self->doubletap));

    ssdSet(self->feature->settings,
           _S"doubletap",
           false,
           stvar(int32, val == 0 ? 0 : npow2(val)));
    setDoubleTapLabel(self, val);
    featureSendSettingCur(self->feature, _S"doubletap");
    return CXUI_Handled;
}

static CxUiResult onSlowMotion(stvlist* cvars, CxUiChangeEvent* ev)
{
    TimeWarpPage* self = stvlNextPtr(cvars);

    ssdSet(self->feature->settings,
           _S"allowslowmo",
           false,
           stvar(bool, cxuiCheckValue(self->allowslowmo)));
    featureSendSettingCur(self->feature, _S"allowslowmo");
    return CXUI_Handled;
}

// Adds a line with a slider and a label for its value
static CxUiSlider* addSlider(TimeWarpPage* self, CxUiGridBox* grid, strref name, int lowest,
                             CxUiChangeFn changed, CxUiLabel** num)
{
    string tip = 0;
    strConcat(&tip, name, _S"_tip");

    CxUiLabel* label = pageLabel(grid, langGet(self->ss, name));
    cxuiWidgetSetAlign(label, CXUI_ALIGN_Start, CXUI_ALIGN_Center);

    CxUiSlider* slider = cxuiSliderCreate(&(CxUiSliderDesc){ .min      = lowest,
                                                             .max      = 5,
                                                             .value    = lowest,
                                                             .step     = 1,
                                                             .pageStep = 1,
                                                             .ticks    = 6 - lowest,
                                                             .length   = 200 });
    cxuiWidgetSetTip(slider, langGet(self->ss, tip));
    cxuiOnChange(slider, changed, stvar(ptr, self));
    cxuiContainerAppend(grid, slider);

    *num = pageLabel(grid, langGet(self->ss, _S"timewarp_doubletap_off"));
    cxuiWidgetSetAlign(*num, CXUI_ALIGN_Start, CXUI_ALIGN_Center);

    CxUiSlider* ret = slider;
    objRelease(&slider);
    strDestroy(&tip);
    return ret;
}

extern bool SettingsPage_make(_In_ SettingsPage* self);   // parent
#define parent_make() SettingsPage_make((SettingsPage*)(self))
bool TimeWarpPage_make(_In_ TimeWarpPage* self)
{
    CxUiBox* box = pageColumn();

    CxUiGridBox* grid = cxuiGridBoxCreate(
        &(CxUiGridBoxDesc){ .ncols = 3, .colGap = 10, .rowGap = 11 });
    cxuiContainerAppend(box, grid);
    self->maxwarp   = addSlider(self, grid, _S"timewarp_maxwarp", 1, onMaxWarp, &self->maxwarpnum);
    self->doubletap = addSlider(self,
                                grid,
                                _S"timewarp_doubletap",
                                0,
                                onDoubleTap,
                                &self->doubletapnum);

    pageSpace(box, 1, 8);
    self->allowslowmo = pageCheck(box,
                                  langGet(self->ss, _S"timewarp_allowslowmo"),
                                  langGet(self->ss, _S"timewarp_allowslowmo_tip"),
                                  onSlowMotion,
                                  self);

    self->h = CxUiWidget(box);
    objRelease(&grid);
    return true;
}

extern bool SettingsPage_update(_In_ SettingsPage* self);   // parent
#define parent_update() SettingsPage_update((SettingsPage*)(self))
bool TimeWarpPage_update(_In_ TimeWarpPage* self)
{
    TimeWarp* feat = self->feature;
    int maxwarp = 0, doubletap = 0;
    bool slowmo = false;

    withReadLock (&feat->lock) {
        maxwarp   = nlog2(ssdVal(int32, feat->settings, _S"maxwarp", 32));
        doubletap = nlog2(ssdVal(int32, feat->settings, _S"doubletap", 0));
        slowmo    = ssdVal(bool, feat->settings, _S"allowslowmo", false);
    }

    cxuiSliderSetValue(self->maxwarp, maxwarp);
    setMaxWarpLabel(self, maxwarp);
    cxuiSliderSetValue(self->doubletap, doubletap);
    setDoubleTapLabel(self, doubletap);
    cxuiCheckSetValue(self->allowslowmo, slowmo);
    return true;
}

// Autogen begins -----
// clang-format off
#include "feature/timewarp/timewarppage.auto.inc"
// clang-format on
// Autogen ends -------
