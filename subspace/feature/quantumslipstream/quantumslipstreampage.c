// ==================== Auto-generated section begins ====================
// clang-format off
// Do not modify the contents of this section; any changes will be lost!
#include <cx/obj.h>
#include <cx/debug/assert.h>
#include <cx/obj/objstdif.h>
#include <cx/container.h>
#include <cx/string.h>
#include "feature/quantumslipstream/quantumslipstreampage.h"
// clang-format on
// ==================== Auto-generated section ends ======================
#include <mod/overlay.h>
#include "ui/subspaceui.h"
#include "ui/win/settingswin.h"

enum ModColumn {
    COL_Title,
    COL_Version,
    COL_State,
    COL_Count
};

static const CxUiColor badcolor  = CXUI_HEX(0xb00000);
static const CxUiColor warncolor = CXUI_HEX(0x805000);

_objfactory_guaranteed ModEntry* ModEntry_create(_In_opt_ strref file)
{
    ModEntry* self;
    self = objInstCreate(ModEntry);

    strDup(&self->file, file);

    objInstInit(self);
    return self;
}

void ModEntry_destroy(_In_ ModEntry* self)
{
    // Autogen begins -----
    strDestroy(&self->file);
    objRelease(&self->info);
    // Autogen ends -------
}

_objinit_guaranteed bool QuantumSlipstreamPage_init(_In_ QuantumSlipstreamPage* self)
{
    // Autogen begins -----
    saInit(&self->entries, object, 1);
    return true;
    // Autogen ends -------
}

_objfactory_guaranteed QuantumSlipstreamPage*
QuantumSlipstreamPage_create(QuantumSlipstream* feature, SubspaceUI* ui)
{
    QuantumSlipstreamPage* self;
    self = objInstCreate(QuantumSlipstreamPage);

    self->feature = feature;
    self->owner   = objGetWeak(SubspaceFeature, feature);
    self->ui      = ui;
    self->ss      = ui->ss;

    self->name = _S"quantumslipstream";
    strDup(&self->title, langGet(self->ss, _S"quantumslipstream_page"));
    strDup(&self->imgname, _S"package");

    objInstInit(self);
    return self;
}

// ---- The list ----------------

static ModEntry* findEntry(sa_ModEntry* entries, strref file)
{
    foreach (sarray, idx, ModEntry*, entry, *entries) {
        if (strEqi(entry->file, file))
            return entry;
    }
    return NULL;
}


static int entrySort(const void* p1, const void* p2)
{
    return strCmpi((*(ModEntry* const*)p1)->file, (*(ModEntry* const*)p2)->file);
}

static void readFolder(QuantumSlipstreamPage* self, sa_ModEntry* files)
{
    VFS* vfs    = self->ss->rootfs;
    string path = 0, err = 0;

    foreach (vfssearch, iter, vfs, self->dir, _S"*.ftl", FS_File, true) {
        // reading a mod that hasn't changed again would take time for nothing
        ModEntry* old   = findEntry(&self->entries, iter.name);
        ModEntry* entry = modentryCreate(iter.name);
        entry->size     = iter.stat.size;
        entry->modified = iter.stat.modified;
        if (old && old->info && old->size == entry->size && old->modified == entry->modified) {
            entry->info = objAcquire(old->info);
        } else {
            pathJoin(&path, self->dir, iter.name);
            entry->info = modinfoRead(vfs, path, &err);
        }
        saPushC(files, object, &entry);
    }

    if (saSize(*files) > 1)
        qsort(files->a, saSize(*files), sizeof(files->a[0]), entrySort);
    strDestroy(&path);
    strDestroy(&err);
}

void QuantumSlipstreamPage_refresh(_In_ QuantumSlipstreamPage* self)
{
    string dir = 0;
    sa_ModEntry files, entries;
    sa_string order, enabled;
    saInit(&files, object, 16);
    saInit(&entries, object, 16);
    saInit(&order, string, 16);
    saInit(&enabled, string, 16);

    quantumslipstreamModDir(self->feature, &dir);
    if (!strEqi(dir, self->dir)) {
        saClear(&self->entries);
        strDup(&self->dir, dir);
    }
    readFolder(self, &files);

    // first those the user has seen before, in their order
    ssdExportTypedArray(self->feature->settings, _S"order", string, &order, false);
    quantumslipstreamEnabledMods(self->feature, &enabled);
    foreach (sarray, idx, string, name, enabled) {
        if (saFind(order, string, name) < 0)
            saPush(&order, string, name);
    }
    foreach (sarray, idx, string, name, order) {
        ModEntry* entry = findEntry(&files, name);
        bool on         = saFind(enabled, string, name) >= 0;
        if (findEntry(&entries, name) || (!entry && !on))
            continue;
        entry          = entry ? objAcquire(entry) : modentryCreate(name);
        entry->missing = !findEntry(&files, name);
        entry->enabled = on;
        saPushC(&entries, object, &entry);
    }
    foreach (sarray, idx, ModEntry*, entry, files) {
        if (!findEntry(&entries, entry->file))
            saPush(&entries, object, entry);
    }

    saDestroy(&self->entries);
    self->entries = entries;

    saDestroy(&files);
    saDestroy(&order);
    saDestroy(&enabled);
    strDestroy(&dir);
}

static ModEntry* selectedEntry(QuantumSlipstreamPage* self)
{
    int64 row = cxuiGridSelected(self->grid);
    return row >= 0 && row < saSize(self->entries) ? self->entries.a[row] : NULL;
}

// Why a mod isn't used, or what is wrong with it
// Returns true if it can't be used
static bool entryProblem(QuantumSlipstreamPage* self, ModEntry* entry, string* out)
{
    bool bad = true;
    strClear(out);
    if (entry->missing) {
        strDup(out, langGet(self->ss, _S"quantumslipstream_missing"));
    } else if (!entry->info) {
        strDup(out, langGet(self->ss, _S"quantumslipstream_unreadable"));
    } else if (entry->enabled) {
        ModBuild* build = quantumslipstreamCurrent(self->feature);
        if (build && !htFind(build->errors, string, entry->file, string, out)) {
            bad = false;
            htFind(build->warnings, string, entry->file, string, out);
        }
        objRelease(&build);
        strDup(out, langGet(self->ss, *out));
    }
    return bad && !strEmpty(*out);
}

static void entryTitle(string* out, ModEntry* entry)
{
    if (entry->info && !strEmpty(entry->info->title)) {
        strDup(out, entry->info->title);
    } else {
        strDup(out, entry->file);
        pathRemoveExt(out, *out);
    }
}

void QuantumSlipstreamPage_fill(_In_ QuantumSlipstreamPage* self, int32 select)
{
    string title = 0, problem = 0;
    cxuiListStoreClear(self->store);
    foreach (sarray, idx, ModEntry*, entry, self->entries) {
        entryTitle(&title, entry);
        bool bad = entryProblem(self, entry, &problem);
        strref state = strEmpty(problem) ? NULL :
            langGet(self->ss, bad ? _S"quantumslipstream_bad" : _S"quantumslipstream_warning");
        int64 row = cxuiListStoreAppend(self->store,
                                        title,
                                        entry->info ? entry->info->version : NULL,
                                        state);
        cxuiListStoreSetCheck(self->store,
                              row,
                              COL_Title,
                              entry->enabled ? CXUI_CHECK_On : CXUI_CHECK_Off);
        if (state)
            cxuiListStoreSetColors(self->store, row, bad ? badcolor : warncolor, (CxUiColor) { 0 });
    }

    if (select >= 0 && select < saSize(self->entries)) {
        cxuiGridSetSelected(self->grid, select, 1, true);
        cxuiGridShowRow(self->grid, select);
    }
    strDestroy(&title);
    strDestroy(&problem);

    quantumslipstreampageUpdateDetails(self);
    quantumslipstreampageUpdateButtons(self);
}

static void addLine(string* text, strref label, strref value)
{
    if (!strEmpty(value))
        strNConcat(text, *text, label, label ? _S" " : NULL, value, _S"\n");
}

void QuantumSlipstreamPage_updateDetails(_In_ QuantumSlipstreamPage* self)
{
    string text = 0, part = 0;
    ModEntry* entry = selectedEntry(self);
    ModBuild* build = quantumslipstreamCurrent(self->feature);

    if (build && !strEmpty(build->err))
        addLine(&text, NULL, langGet(self->ss, build->err));
    objRelease(&build);

    if (entry) {
        entryProblem(self, entry, &part);
        addLine(&text, NULL, part);
        addLine(&text, langGet(self->ss, _S"quantumslipstream_file"), entry->file);
        if (entry->info) {
            addLine(&text, langGet(self->ss, _S"quantumslipstream_author"), entry->info->author);
            addLine(&text, langGet(self->ss, _S"quantumslipstream_url"), entry->info->url);
            if (!strEmpty(entry->info->description))
                strNConcat(&text, text, _S"\n", entry->info->description);
        }
    } else if (saSize(self->entries) == 0) {
        addLine(&text, NULL, langGet(self->ss, _S"quantumslipstream_none"));
    }

    cxuiTextAreaSetText(self->details, text);
    strDestroy(&text);
    strDestroy(&part);
}

void QuantumSlipstreamPage_updateButtons(_In_ QuantumSlipstreamPage* self)
{
    bool locked = featureIsLocked(self->feature);
    int64 row   = cxuiGridSelected(self->grid);
    int32 count = saSize(self->entries);

    cxuiWidgetSetEnabled(self->loc, !locked);
    bool custom = !locked && cxuiRadioGroupIndex(self->loc) == QSLOC_Custom - QSLOC_Default;
    cxuiWidgetSetEnabled(self->custom, custom);
    cxuiWidgetSetEnabled(self->browse, custom);
    cxuiWidgetSetEnabled(self->grid, !locked);
    cxuiWidgetSetEnabled(self->up, !locked && row > 0 && row < count);
    cxuiWidgetSetEnabled(self->down, !locked && row >= 0 && row < count - 1);
    cxuiLabelSetText(self->notice,
                     langGet(self->ss,
                             locked ? _S"quantumslipstream_locked" : _S"quantumslipstream_order"));
}

// Keeps the list in the settings, and has it applied
void QuantumSlipstreamPage_save(_In_ QuantumSlipstreamPage* self)
{
    sa_string order, enabled;
    saInit(&order, string, 16);
    saInit(&enabled, string, 16);
    foreach (sarray, idx, ModEntry*, entry, self->entries) {
        saPush(&order, string, entry->file);
        if (entry->enabled)
            saPush(&enabled, string, entry->file);
    }

    ssdLockedTransaction(self->feature->settings)
    {
        ssdImportTypedArray(self->feature->settings, _S"order", string, order);
        ssdImportTypedArray(self->feature->settings, _S"mods", string, enabled);
    }
    saDestroy(&order);
    saDestroy(&enabled);

    quantumslipstreamChanged(self->feature);
}

void QuantumSlipstreamPage_move(_In_ QuantumSlipstreamPage* self, int32 by)
{
    int32 row = (int32)cxuiGridSelected(self->grid);
    int32 to  = row + by;
    if (row < 0 || to < 0 || row >= saSize(self->entries) || to >= saSize(self->entries) ||
        featureIsLocked(self->feature))
        return;

    ModEntry* entry      = self->entries.a[row];
    self->entries.a[row] = self->entries.a[to];
    self->entries.a[to]  = entry;
    quantumslipstreampageFill(self, to);
    quantumslipstreampageSave(self);
}

// ---- Events ----------------

static CxUiResult onUp(stvlist* cvars, CxUiActivateEvent* ev)
{
    QuantumSlipstreamPage* self = stvlNextPtr(cvars);
    quantumslipstreampageMove(self, -1);
    return CXUI_Handled;
}

static CxUiResult onDown(stvlist* cvars, CxUiActivateEvent* ev)
{
    QuantumSlipstreamPage* self = stvlNextPtr(cvars);
    quantumslipstreampageMove(self, 1);
    return CXUI_Handled;
}

static CxUiResult onSelect(stvlist* cvars, CxUiChangeEvent* ev)
{
    QuantumSlipstreamPage* self = stvlNextPtr(cvars);
    quantumslipstreampageUpdateDetails(self);
    quantumslipstreampageUpdateButtons(self);
    return CXUI_Handled;
}

static CxUiResult onCheck(stvlist* cvars, CxUiCheckEvent* ev)
{
    QuantumSlipstreamPage* self = stvlNextPtr(cvars);
    if (ev->item >= (uint64)saSize(self->entries) || featureIsLocked(self->feature))
        return CXUI_Handled;

    // the grid sets the box itself
    self->entries.a[ev->item]->enabled = ev->state == CXUI_CHECK_On;
    quantumslipstreampageSave(self);
    return CXUI_Default;
}

static void folderChanged(QuantumSlipstreamPage* self)
{
    quantumslipstreampageRefresh(self);
    quantumslipstreampageFill(self, -1);
    quantumslipstreamChanged(self->feature);
}

static CxUiResult onLocation(stvlist* cvars, CxUiChangeEvent* ev)
{
    QuantumSlipstreamPage* self = stvlNextPtr(cvars);
    int32 loc                   = QSLOC_Default + cxuiRadioGroupIndex(self->loc);
    ssdSet(self->feature->settings, _S"loc", true, stvar(int32, loc));
    folderChanged(self);
    return CXUI_Handled;
}

static void setCustom(QuantumSlipstreamPage* self, strref dir)
{
    ssdSet(self->feature->settings, _S"custom", true, stvar(strref, dir));
    folderChanged(self);
}

static CxUiResult onCustom(stvlist* cvars, CxUiCommitEvent* ev)
{
    QuantumSlipstreamPage* self = stvlNextPtr(cvars);
    string dir = 0, old = 0;

    pathFromPlatform(&dir, cxuiTextFieldText(self->custom));
    pathNormalize(&dir);
    ssdStringOut(self->feature->settings, _S"custom", &old);
    if (!strEq(dir, old))
        setCustom(self, dir);

    strDestroy(&dir);
    strDestroy(&old);
    return CXUI_Handled;
}

static CxUiResult onBrowse(stvlist* cvars, CxUiActivateEvent* ev)
{
    QuantumSlipstreamPage* self = stvlNextPtr(cvars);
    string dir                  = 0;

    strDup(&dir, self->dir);
    if (pageBrowseFolder(self->ui->settingsw->win,
                         langGet(self->ss, _S"quantumslipstream_browse_title"),
                         &dir)) {
        setCustom(self, dir);
        pathToPlatform(&dir, dir);
        cxuiTextFieldSetText(self->custom, dir);
    }

    strDestroy(&dir);
    return CXUI_Handled;
}

static CxUiResult onOpen(stvlist* cvars, CxUiActivateEvent* ev)
{
    QuantumSlipstreamPage* self = stvlNextPtr(cvars);
    string path                 = 0;

    // only the default folder is ours to make
    if (cxuiRadioGroupIndex(self->loc) == 0)
        vfsCreateAll(self->ss->rootfs, self->dir);
    pathToPlatform(&path, self->dir);
    openFolder(path);

    strDestroy(&path);
    return CXUI_Handled;
}

static CxUiResult onRefresh(stvlist* cvars, CxUiActivateEvent* ev)
{
    folderChanged((QuantumSlipstreamPage*)stvlNextPtr(cvars));
    return CXUI_Handled;
}

// ---- The page ----------------

extern bool SettingsPage_make(_In_ SettingsPage* self);   // parent
#define parent_make() SettingsPage_make((SettingsPage*)(self))
bool QuantumSlipstreamPage_make(_In_ QuantumSlipstreamPage* self)
{
    Subspace* ss = self->ss;
    CxUiBox* box = pageColumn();

    pageTitle(box, langGet(ss, _S"quantumslipstream_location"));
    self->loc = pageRadioGroup(box, 2, onLocation, self);
    pageRadio(self->loc,
              langGet(ss, _S"quantumslipstream_default"),
              langGet(ss, _S"quantumslipstream_default_tip"));
    CxUiBox* row = pageRow(self->loc, 9);
    pageRadio(row,
              langGet(ss, _S"quantumslipstream_custom"),
              langGet(ss, _S"quantumslipstream_custom_tip"));
    self->custom = pageTextField(row, 0, NULL, self);
    cxuiOnCommit(self->custom, onCustom, stvar(ptr, self));
    self->browse = pageButton(row, langGet(ss, _S"settings_ftl_browse"), onBrowse, self);

    row = pageRow(box, 9);
    pageButton(row, langGet(ss, _S"quantumslipstream_open"), onOpen, self);
    pageButton(row, langGet(ss, _S"quantumslipstream_refresh"), onRefresh, self);

    pageSeparator(box);
    self->notice = pageText(box, langGet(ss, _S"quantumslipstream_order"), 17);

    CxUiGridColumn cols[COL_Count] = {
        { .title = langGet(ss, _S"quantumslipstream_mod"),
          .flags = CXUI_COL_Stretch | CXUI_COL_CheckBox },
        { .title = langGet(ss, _S"quantumslipstream_version"), .width = cxuiLen(90) },
        { .title = langGet(ss, _S"quantumslipstream_state"), .width = cxuiLen(90) },
    };
    self->store = cxuiListStoreCreate(COL_Count);
    CxUiGrid* grid = cxuiGridCreate(&(CxUiGridDesc){ .columns   = cols,
                                                     .ncolumns  = COL_Count,
                                                     .rowHeight = cxuiLen(21) });
    self->grid = grid;
    cxuiGridSetSource(grid, ObjInst(self->store));
    cxuiWidgetSetNaturalSize(grid, cxuiLen(100), cxuiLen(100));
    cxuiWidgetSetExpand(grid, CXUI_EXPAND_Both);
    cxuiOnChange(grid, onSelect, stvar(ptr, self));
    cxuiOnCheck(grid, onCheck, stvar(ptr, self));
    CxUiPanel* frame = cxuiPanelCreate(&(CxUiPanelDesc){ .border = 1 });
    cxuiWidgetSetExpand(frame, CXUI_EXPAND_Both);
    cxuiContainerAppend(frame, grid);
    cxuiContainerAppend(box, frame);
    objRelease(&frame);
    objRelease(&grid);

    row        = pageRow(box, 9);
    self->up   = pageButton(row, langGet(ss, _S"quantumslipstream_up"), onUp, self);
    self->down = pageButton(row, langGet(ss, _S"quantumslipstream_down"), onDown, self);

    CxUiTextArea* details = cxuiTextAreaCreate(
        &(CxUiTextAreaDesc){ .wrap = true, .readOnly = true, .lines = 9 });
    self->details = details;
    cxuiWidgetSetExpand(details, CXUI_EXPAND_H);
    cxuiContainerAppend(box, details);
    objRelease(&details);

    self->h = CxUiWidget(box);
    return true;
}

extern bool SettingsPage_show(_In_ SettingsPage* self);   // parent
#define parent_show() SettingsPage_show((SettingsPage*)(self))
bool QuantumSlipstreamPage_show(_In_ QuantumSlipstreamPage* self)
{
    // the files may have changed since
    int32 sel = (int32)cxuiGridSelected(self->grid);
    quantumslipstreampageRefresh(self);
    quantumslipstreampageFill(self, sel);
    return parent_show();
}

extern bool SettingsPage_update(_In_ SettingsPage* self);   // parent
#define parent_update() SettingsPage_update((SettingsPage*)(self))
bool QuantumSlipstreamPage_update(_In_ QuantumSlipstreamPage* self)
{
    SSDNode* sets = self->feature->settings;
    string dir    = 0;

    int32 loc = ssdVal(int32, sets, _S"loc", QSLOC_Default);
    cxuiRadioGroupSetIndex(self->loc, loc == QSLOC_Custom ? 1 : 0);
    ssdStringOut(sets, _S"custom", &dir);
    pathToPlatform(&dir, dir);
    pageSetText(self->custom, dir);
    strDestroy(&dir);

    quantumslipstreampageFill(self, (int32)cxuiGridSelected(self->grid));
    return true;
}

void QuantumSlipstreamPage_destroy(_In_ QuantumSlipstreamPage* self)
{
    // Autogen begins -----
    strDestroy(&self->dir);
    saDestroy(&self->entries);
    objRelease(&self->store);
    // Autogen ends -------
}
// Autogen begins -----
// clang-format off
#include "feature/quantumslipstream/quantumslipstreampage.auto.inc"
// clang-format on
// Autogen ends -------
