// ==================== Auto-generated section begins ====================
// clang-format off
// Do not modify the contents of this section; any changes will be lost!
#include <cx/obj.h>
#include <cx/debug/assert.h>
#include <cx/obj/objstdif.h>
#include <cx/container.h>
#include <cx/string.h>
#include "ui/panel/notes/notespanel.h"
// clang-format on
// ==================== Auto-generated section ends ======================
#include <cx/time.h>
#include "run/runedit.h"
#include "run/runinfo.h"
#include "ui/subspaceui.h"
#include "ui/widget/colors.h"

// after the last key
#define SAVE_DELAY timeS(1)

_objfactory_guaranteed NotesPanel* NotesPanel_create(SubspaceUI* ui)
{
    NotesPanel* self;
    self = objInstCreate(NotesPanel);

    self->ss = ui->ss;
    self->ui = ui;
    strDup(&self->title, langGet(self->ss, _S"panel_notes"));
    self->name = _S"notes";

    objInstInit(self);
    return self;
}

void NotesPanel_save(_In_ NotesPanel* self)
{
    if (!self->edited)
        return;

    cxuiTimerStop(self->timer);
    self->edited = !runeditSetNotes(self->ss, self->runid, cxuiTextAreaText(self->area));
}

static CxUiResult onEdit(stvlist* cvars, CxUiChangeEvent* ev)
{
    NotesPanel* self = stvlNextPtr(cvars);
    self->edited     = self->runid > 0;
    cxuiTimerStop(self->timer);
    cxuiTimerStart(self->timer);
    return CXUI_Handled;
}

static CxUiResult onLeave(stvlist* cvars, CxUiCommitEvent* ev)
{
    NotesPanel_save(stvlNextPtr(cvars));
    return CXUI_Handled;
}

static CxUiResult onTimer(stvlist* cvars, CxUiTimerEvent* ev)
{
    NotesPanel_save(stvlNextPtr(cvars));
    return CXUI_Handled;
}

extern bool Panel_make(_In_ Panel* self);   // parent
#define parent_make() Panel_make((Panel*)(self))
bool NotesPanel_make(_In_ NotesPanel* self)
{
    self->timer = cxuiTimerCreate(SAVE_DELAY, CXUI_Timer_OneShot, onTimer, stvar(ptr, self));

    CxUiLabel* hint = cxuiLabelCreate(&(CxUiLabelDesc){ .text  = langGet(self->ss, _S"notes_norun"),
                                                        .align = CXUI_TEXT_Center,
                                                        .wrap  = true,
                                                        .color = colorTextDisabled });
    cxuiWidgetSetExpand(hint, CXUI_EXPAND_H);
    self->empty = cxuiPanelCreate(&(CxUiPanelDesc){ .bg = colorPanel, .margin = { 10, 20, 10, 20 } });
    cxuiWidgetSetExpand(self->empty, CXUI_EXPAND_Both);
    cxuiContainerAppend(self->empty, hint);

    self->area = cxuiTextAreaCreate(&(CxUiTextAreaDesc){ .columns = 10, .lines = 1, .wrap = true });
    cxuiOnChange(self->area, onEdit, stvar(ptr, self));
    cxuiOnCommit(self->area, onLeave, stvar(ptr, self));
    self->frame = cxuiTextFrameCreate(&(CxUiTextFrameDesc){ .field    = CxUiTextField(self->area),
                                                            .padding  = { 6, 5 },
                                                            .noBorder = true,
                                                            .drawnScrollBar = true });
    CxUiPalette* dark = cxuiPaletteDark();
    CxUiPalette* pal  = cxuiPaletteClone(dark);
    cxuiPaletteSetColor(pal, CXUI_PAL_Input, colorPanel);
    cxuiPaletteSetColor(pal, CXUI_PAL_InputText, colorText);
    cxuiPaletteSetColor(pal, CXUI_PAL_ScrollTrack, colorPanel);
    cxuiWidgetSetPalette(self->frame, pal);
    cxuiWidgetSetExpand(self->frame, CXUI_EXPAND_Both);

    self->zbox = cxuiZBoxCreate(NULL);
    cxuiWidgetSetExpand(self->zbox, CXUI_EXPAND_Both);
    cxuiContainerAppend(self->zbox, self->empty);
    cxuiContainerAppend(self->zbox, self->frame);
    self->h = objAcquire(CxUiWidget(self->zbox));

    objRelease(&pal);
    objRelease(&dark);
    objRelease(&hint);
    return parent_make();
}

extern bool Panel_update(_In_ Panel* self);   // parent
#define parent_update() Panel_update((Panel*)(self))
bool NotesPanel_update(_In_ NotesPanel* self)
{
    RunInfo* run = subspaceRun(self->ss);
    string notes = 0;
    int64 runid  = 0;
    if (run) {
        withReadLock (&run->lock) {
            runid = max(run->runid, 0);
            strDup(&notes, run->notes);
        }
    }
    objRelease(&run);

    if (runid != self->runid) {
        NotesPanel_save(self);   // those of the run before
        self->edited = false;
    }
    // what is being written goes over what comes from elsewhere
    if (!self->edited && (runid != self->runid || !strEq(notes, cxuiTextAreaText(self->area)))) {
        int32 caret = runid == self->runid ? cxuiTextAreaCaret(self->area) : 0;
        cxuiTextAreaSetText(self->area, notes);
        cxuiTextAreaSetCaret(self->area, caret);
    }
    self->runid = runid;
    cxuiZBoxSetActive(self->zbox, runid > 0 ? 1 : 0);

    strDestroy(&notes);
    return parent_update();
}

void NotesPanel_destroy(_In_ NotesPanel* self)
{
    // Autogen begins -----
    objRelease(&self->zbox);
    objRelease(&self->empty);
    objRelease(&self->frame);
    objRelease(&self->area);
    objRelease(&self->timer);
    // Autogen ends -------
}

// Autogen begins -----
// clang-format off
#include "ui/panel/notes/notespanel.auto.inc"
// clang-format on
// Autogen ends -------
