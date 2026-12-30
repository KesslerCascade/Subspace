// ==================== Auto-generated section begins ====================
// clang-format off
// Do not modify the contents of this section; any changes will be lost!
#include <cx/obj.h>
#include <cx/debug/assert.h>
#include <cx/obj/objstdif.h>
#include <cx/container.h>
#include <cx/string.h>
#include "ui/page/summaryimage/summaryimagepage.h"
// clang-format on
// ==================== Auto-generated section ends ======================
#include "ui/subspaceui.h"
#include "ui/summaryimage/share.h"

_objfactory_guaranteed SummaryImagePage* SummaryImagePage_create(SubspaceUI* ui)
{
    SummaryImagePage* self;
    self = objInstCreate(SummaryImagePage);

    self->ui = ui;
    self->ss = ui->ss;

    self->name = _S"summaryimage";
    strDup(&self->title, langGet(self->ss, _S"summaryimage"));
    strDup(&self->imgname, _S"share-small-black");

    objInstInit(self);
    return self;
}

static void updateActive(SummaryImagePage* self)
{
    for (int i = 0; i < SIP_Count; i++) {
        SummaryImagePart parent = summaryImageParts[i].parent;
        if (parent != SIP_Count)
            cxuiWidgetSetEnabled(self->checks[i], cxuiCheckValue(self->checks[parent]));
    }
}

static CxUiResult onCheck(stvlist* cvars, CxUiChangeEvent* ev)
{
    SummaryImagePage* self = stvlNextPtr(cvars);
    for (int i = 0; i < SIP_Count; i++) {
        bool on = cxuiCheckValue(self->checks[i]);
        if (on != summaryImageHasPart(self->ss, i))
            summaryImageSetPart(self->ss, i, on);
    }
    updateActive(self);
    return CXUI_Handled;
}

extern bool SettingsPage_make(_In_ SettingsPage* self);   // parent
#define parent_make() SettingsPage_make((SettingsPage*)(self))
bool SummaryImagePage_make(_In_ SummaryImagePage* self)
{
    CxUiBox* box = pageColumn();

    pageTitle(box, langGet(self->ss, _S"summaryimage"));
    pageText(box, langGet(self->ss, _S"summaryimage_long"), 45);

    for (int i = 0; i < SIP_Count; i++) {
        CxUiBox* row = pageRow(box, 0);
        if (summaryImageParts[i].parent != SIP_Count)
            pageSpace(row, 18, 1);
        strref text     = langGet(self->ss, (strref)summaryImageParts[i].text);
        self->checks[i] = pageCheck(row, text, NULL, onCheck, self);
    }

    self->h = CxUiWidget(box);
    return true;
}

extern bool SettingsPage_update(_In_ SettingsPage* self);   // parent
#define parent_update() SettingsPage_update((SettingsPage*)(self))
bool SummaryImagePage_update(_In_ SummaryImagePage* self)
{
    for (int i = 0; i < SIP_Count; i++)
        cxuiCheckSetValue(self->checks[i], summaryImageHasPart(self->ss, i));
    updateActive(self);
    return true;
}

// Autogen begins -----
// clang-format off
#include "ui/page/summaryimage/summaryimagepage.auto.inc"
// clang-format on
// Autogen ends -------
