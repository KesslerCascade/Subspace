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
#include "ui/widget/colors.h"

_objfactory_guaranteed SummaryRow* SummaryRow_create(bool bar)
{
    SummaryRow* self;
    self = objInstCreate(SummaryRow);

    self->bar   = bar;
    self->color = colorText;

    objInstInit(self);
    return self;
}

void SummaryRow_destroy(_In_ SummaryRow* self)
{
    // Autogen begins -----
    strDestroy(&self->number);
    strDestroy(&self->name);
    strDestroy(&self->shortname);
    strDestroy(&self->tip);
    strDestroy(&self->iconname);
    strDestroy(&self->price);
    strDestroy(&self->fatesector);
    // Autogen ends -------
}

// Autogen begins -----
// clang-format off
#include "ui/panel/runsummary/summaryrow.auto.inc"
// clang-format on
// Autogen ends -------
