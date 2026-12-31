// ==================== Auto-generated section begins ====================
// clang-format off
// Do not modify the contents of this section; any changes will be lost!
#include <cx/obj.h>
#include <cx/debug/assert.h>
#include <cx/obj/objstdif.h>
#include <cx/container.h>
#include <cx/string.h>
#include "ui/subspaceui.h"
// clang-format on
// ==================== Auto-generated section ends ======================
#include "gamedata/gamedata.h"

#include "ui/image/gameimage.h"
#include "ui/image/imageload.h"
#include "ui/util/uiupdatedispatch.h"
#include "ui/win/mainwin.h"
#include "ui/win/restorewin.h"
#include "ui/win/runhistory.h"
#include "ui/win/settingswin.h"

#include <cx/format.h>
#include <cxui.h>

typedef struct ListenerInfo {
    Weak(ObjInst)* obj;
    uiNotifyCallback cb;
} ListenerInfo;

void ListenerInfo_dtor(stype st, stgeneric* gen, flags_t flags)
{
    ListenerInfo* l = (ListenerInfo*)gen->st_opaque;
    objDestroyWeak(&l->obj);
}

intptr ListenerInfo_cmp(stype st, stgeneric gen1, stgeneric gen2, flags_t flags)
{
    ListenerInfo* l1 = (ListenerInfo*)gen1.st_opaque;
    ListenerInfo* l2 = (ListenerInfo*)gen2.st_opaque;

    if (l1->obj->_inst != l2->obj->_inst)
        return l1->obj->_inst - l2->obj->_inst;

    return (intptr_t)l1->cb - (intptr_t)l2->cb;
}

void ListenerInfo_copy(stype st, stgeneric* dest, stgeneric src, flags_t flags)
{
    ListenerInfo* d = (ListenerInfo*)dest->st_opaque;
    ListenerInfo* s = (ListenerInfo*)src.st_opaque;

    d->obj = objCloneWeak(s->obj);
    d->cb  = s->cb;
}

static stDefine(ListenerInfo) {
    .id    = stTypeId(opaque),
    .size  = sizeof(ListenerInfo),
    .flags = stFlag(PassPtr),
    .ops   = { .dtor = ListenerInfo_dtor, .cmp = ListenerInfo_cmp, .copy = ListenerInfo_copy },
};

#define SType_ListenerInfo                         ListenerInfo*
#define STStorageType_ListenerInfo                 ListenerInfo
#define STypeArg_ListenerInfo(type, val)           stgeneric(opaque, &(val))
#define STypeArgPtr_ListenerInfo(type, val)        &stgeneric(opaque, val)
#define STypeCheckedArg_ListenerInfo(type, val)    stType(type), stArg(type, val)
#define STypeCheckedPtrArg_ListenerInfo(type, val) stType(type), stArgPtr(type, val)
saDeclare(ListenerInfo);

_objfactory_guaranteed SubspaceUI* SubspaceUI_create(Subspace* subspace)
{
    SubspaceUI* self;
    self = objInstCreate(SubspaceUI);

    self->ss = subspace;

    objInstInit(self);
    return self;
}

_objinit_guaranteed bool SubspaceUI_init(_In_ SubspaceUI* self)
{
    // Autogen begins -----
    htInit(&self->images, string, object, 16);
    rwlockInit(&self->listenerlock);
    htInit(&self->listeners, string, sarray, 16);
    return true;
    // Autogen ends -------
}

static bool styleFunc(stvlist* cvars, stvlist* args)
{
    styleControls();
    return true;
}

bool SubspaceUI_initialize(_In_ SubspaceUI* self)
{
    if (!cxuiStart(&(CxUiStartDesc){ .name = _S"Subspace", .appId = _S"subspace" }))
        return false;
    cxuiCallSync(closureCreate(styleFunc, stvNone));

    self->uiq = cxuiQueue();
    return self->uiq != NULL;
}

bool SubspaceUI_shutdown(_In_ SubspaceUI* self)
{
    if (!self->uiq)
        return false;

    ssuiStop(self);
    cxuiShutdown();

    return true;
}

static bool uiStartFunc(stvlist* cvars, stvlist* args)
{
    SubspaceUI* ui = stvlNextObj(cvars, SubspaceUI);
    if (!ui)
        return false;

    ui->mainw = mainwinCreate(ui);
    if (!mainwinMake(ui->mainw))
        return false;
    ui->settingsw = settingswinCreate(ui);
    mainwinShow(ui->mainw);

    return true;
}

void SubspaceUI_start(_In_ SubspaceUI* self)
{
    if (self->started)
        return;

    // load language translations
    string lang = 0;
    ssdStringOutD(self->ss->settings, _S"ui/lang", &lang, _S"en-us");
    if (!langLoad(self->ss, lang)) {
        fatalError(_S"Could not load any UI language.", false);
    }
    strDestroy(&lang);

    // The windows have to be made on the UI thread
    cxuiCallSync(closureCreate(uiStartFunc, stvar(object, self)));
    self->started = true;
}

static bool uiStopFunc(stvlist* cvars, stvlist* args)
{
    SubspaceUI* ui = stvlNextObj(cvars, SubspaceUI);
    if (!ui)
        return false;

    if (ui->runhistw)
        runhistorywinFinish(ui->runhistw);
    if (ui->restorew)
        restorewinFinish(ui->restorew);
    settingswinFinish(ui->settingsw);
    mainwinFinish(ui->mainw);
    objRelease(&ui->runhistw);
    objRelease(&ui->restorew);
    objRelease(&ui->settingsw);
    objRelease(&ui->mainw);
    htClear(&ui->images);

    return true;
}

void SubspaceUI_stop(_In_ SubspaceUI* self)
{
    if (!self->started)
        return;

    // Wait for the windows to go, since they use the language database released below
    cxuiCallSync(closureCreate(uiStopFunc, stvar(object, self)));
    self->started = false;

    langUnload(self->ss);
}

void SubspaceUI_destroy(_In_ SubspaceUI* self)
{
    // Autogen begins -----
    objRelease(&self->uiq);
    objRelease(&self->mainw);
    objRelease(&self->settingsw);
    objRelease(&self->runhistw);
    objRelease(&self->restorew);
    htDestroy(&self->images);
    rwlockDestroy(&self->listenerlock);
    htDestroy(&self->listeners);
    // Autogen ends -------
}

void SubspaceUI_update(_In_ SubspaceUI* self)
{
    UIUpdateDispatch* disp = uiupdatedispatchAll(self);
    tqRun(self->uiq, &disp);
}

void SubspaceUI_updateMain(_In_ SubspaceUI* self, _In_opt_ strref panel)
{
    UIUpdateDispatch* disp = uiupdatedispatchMainWin(self, panel);
    tqRun(self->uiq, &disp);
}

void SubspaceUI_updateSettings(_In_ SubspaceUI* self, _In_opt_ strref page)
{
    UIUpdateDispatch* disp = uiupdatedispatchSettings(self, page);
    tqRun(self->uiq, &disp);
}

// Gets an image in the data directory. It is borrowed, and lives until the UI is stopped.
_Ret_opt_valid_ CxUiImage* SubspaceUI_image(_In_ SubspaceUI* self, _In_opt_ strref name,
                                            float32 scale)
{
    CxUiImage* ret = NULL;
    int32 dpi      = (int32)(scale * 96 + 0.5f);
    string key = 0, path = 0;
    if (strEmpty(name))
        return NULL;

    strFormat(&key, _S"${string}@${int}", stvar(strref, name), stvar(int32, dpi));

    if (!htFind(self->images, string, key, object, &ret, HT_Borrow)) {
        strNConcat(&path, _S"subspace:/", name, _S".svg");
        ImageLoad* load = imageloadLoadFile(_S"svg", self->ss->fs, path);
        if (load) {
            load->preferred_dpi = dpi;
            if (imageDriverSvg(load)) {
                Image* img = load->image;
                ret = cxuiImageCreateRGBA(img->width, img->height, img->width * 4, img->pixels);
            }
            objRelease(&load);
        }
        if (ret) {
            htelem elem = htInsertC(&self->images, string, key, object, &ret);
            ret         = (CxUiImage*)hteVal(self->images, object, elem);
        }
    }

    strDestroy(&key);
    strDestroy(&path);
    return ret;
}

_Ret_opt_valid_ CxUiImage* SubspaceUI_gameImage(_In_ SubspaceUI* self, _In_opt_ strref type,
                                                _In_opt_ strref name, float32 scale, int32 maxw,
                                                int32 maxh)
{
    CxUiImage* ret = NULL;
    string key     = 0;
    GameData* data = subspaceData(self->ss);
    if (!data)
        return NULL;

    // Mods and other copies of FTL can have another picture for the same thing
    strFormat(&key,
              _S"game${uint}:${string1}/${string2}@${int1},${int2},${int3}",
              stvar(uint32, data->id),
              stvar(strref, type),
              stvar(strref, name),
              stvar(int32, (int32)(scale * 96 + 0.5f)),
              stvar(int32, maxw),
              stvar(int32, maxh));

    if (!htFind(self->images, string, key, object, &ret, HT_Borrow)) {
        if (gamedataState(data) == GD_Available) {
            Image* img = gameImageLoad(data, type, name);
            if (img) {
                float32 fit = min(scale,
                                  min((float32)maxw / img->width, (float32)maxh / img->height));
                int32 w     = max((int32)(img->width * fit + 0.5f), 1);
                int32 h     = max((int32)(img->height * fit + 0.5f), 1);
                if (gameImageResize(img, w, h))
                    ret = cxuiImageCreateRGBA(w, h, w * 4, img->pixels);
            }
            objRelease(&img);
        }
        if (ret) {
            htelem elem = htInsertC(&self->images, string, key, object, &ret);
            ret         = (CxUiImage*)hteVal(self->images, object, elem);
        }
    }

    objRelease(&data);
    strDestroy(&key);
    return ret;
}

bool SubspaceUI_listen(_In_ SubspaceUI* self, ObjInst* listener, uiNotifyCallback func,
                       _In_opt_ strref event)
{
    withWriteLock (&self->listenerlock) {
        htelem elem = htFind(self->listeners, strref, event, none, NULL);
        if (!elem) {
            sa_ListenerInfo newlist;
            saInit(&newlist, ListenerInfo, 1);
            elem = htInsertC(&self->listeners, strref, event, sarray, &newlist);
        }
        sa_ListenerInfo* list = (sa_ListenerInfo*)hteValPtr(self->listeners, sarray, elem);
        ListenerInfo ninfo    = { 0 };
        ninfo.obj             = objGetWeak(ObjInst, listener);
        ninfo.cb              = func;
        saPushC(list, ListenerInfo, &ninfo);
    }

    return true;
}

void SubspaceUI__notify(_In_ SubspaceUI* self, _In_opt_ strref event, int n, stvar params[])
{
    bool ret = false;

    // create a single dispatch event since all UI notifies run serially anyway
    UINotifyDispatch* ndisp = uinotifydispatchCreate(self, event, n, params);
    tqRun(self->uiq, &ndisp);
}

/* ---------- Notify Dispatch ---------- */

_objfactory_guaranteed UINotifyDispatch*
UINotifyDispatch_create(SubspaceUI* ui, _In_opt_ strref event, int n, stvar params[])
{
    UINotifyDispatch* self;
    self = objInstCreate(UINotifyDispatch);

    self->ui = objAcquire(ui);
    strDup(&self->event, event);
    saInit(&self->params, stvar, n);
    for (int i = 0; i < n; i++) {
        saPush(&self->params, stvar, params[i]);
    }

    objInstInit(self);

    return self;
}

uint32 UINotifyDispatch_run(_In_ UINotifyDispatch* self, _In_ TaskQueue* tq, _In_ TQWorker* worker,
                            _Inout_ TaskControl* tcon)

{
    SubspaceUI* ui = self->ui;

    sa_ListenerInfo removed;
    saInit(&removed, ListenerInfo, 1);

    withReadLock (&ui->listenerlock) {
        htelem elem = htFind(ui->listeners, strref, self->event, none, NULL);
        if (elem) {
            sa_ListenerInfo* list = (sa_ListenerInfo*)hteValPtr(ui->listeners, sarray, elem);

            // dispatch the events in separate threads
            for (int i = 0, imax = saSize(*list); i < imax; i++) {
                ListenerInfo* lent = &list->a[i];
                ObjInst* sub       = objAcquireFromWeak(ObjInst, lent->obj);
                if (sub) {
                    stvlist params;
                    stvlInitSA(&params, self->params);
                    lent->cb(sub, self->event, &params);
                    objRelease(&sub);
                } else {
                    saPush(&removed, ListenerInfo, *lent);
                }
            }
        }
    }

    // clean up any listeners that don't exist anymore
    if (saSize(removed) > 0) {
        for (int i = 0, imax = saSize(removed); i < imax; i++) {
            withWriteLock (&ui->listenerlock) {
                htelem elem = htFind(ui->listeners, strref, self->event, none, NULL);
                if (elem) {
                    sa_ListenerInfo* list = (sa_ListenerInfo*)
                        hteValPtr(ui->listeners, sarray, elem);

                    saFindRemove(list, ListenerInfo, removed.a[i]);
                }
            }
        }
    }
    saDestroy(&removed);

    return TASK_Result_Success;
}

void UINotifyDispatch_destroy(_In_ UINotifyDispatch* self)
{
    // Autogen begins -----
    objRelease(&self->ui);
    strDestroy(&self->event);
    saDestroy(&self->params);
    // Autogen ends -------
}

// Autogen begins -----
// clang-format off
#include "ui/subspaceui.auto.inc"
// clang-format on
// Autogen ends -------
