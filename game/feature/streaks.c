#include "streaks.h"

#include <stddef.h>
#include "ftl/blueprintmanager.h"
#include "ftl/graphics/colors.h"
#include "ftl/graphics/csurface.h"
#include "ftl/graphics/freetype.h"
#include "ftl/shipbuilder.h"
#include "ftl/shipmanager.h"
#include "patch/patchlist.h"
#include "control.h"

// below the seed
#define HANGAR_FONT 13
#define HANGAR_X    958
#define HANGAR_Y    36

static bool otherShip(ShipBuilder* sb, strref want)
{
    ShipManager* ship = ShipBuilder_currentShip(sb);
    if (strEmpty(want) || !ship)
        return false;
    basic_string* name = ShipBlueprint_blueprintName(ShipManager_myBlueprint(ship));
    return !strEq((strref)name->buf, want);
}

void streaksRenderHangar(ShipBuilder* sb)
{
    StreaksSettings* settings = Streaks_feature.settings;
    if (!Streaks_feature.enabled || strEmpty(settings->hangar))
        return;

    GL_Color color = { 1, 0.69f, 0.13f, 1 };
    GL_Color other = { 1, 0.35f, 0.3f, 1 };
    basic_string text;
    basic_string_set_str(&text, settings->hangar);
    CSurface_GL_SetColor(otherShip(sb, settings->hangarship) ? other : color);
    easy_printRightAlign(HANGAR_FONT, HANGAR_X, HANGAR_Y, &text);
    basic_string_destroy(&text);
    CSurface_GL_SetColor(COLOR_WHITE);
}

// ---- Patching ----------------

Patch* Streaks_patches[] = { &patch_ShipBuilder_OnRender, 0 };

FeatureSettingsSpec Streaks_spec = {
    .size = sizeof(StreaksSettings),
    .ent  = { { .name = _S"hangar", .type = CF_STRING, .off = offsetof(StreaksSettings, hangar) },
             { .name = _S"hangarship", .type = CF_STRING, .off = offsetof(StreaksSettings, hangarship) },
             { 0 } }
};

SubspaceFeature Streaks_feature = {
    .name            = _S"Streaks",
    .settingsspec    = &Streaks_spec,
    .requiredPatches = Streaks_patches,
    .requiredSymbols = { &SYM(CSurface_GL_SetColor),
                        &SYM(freetype_easy_printRightAlign),
                        &SYM(ShipBlueprint_blueprintName_offset),
                        &SYM(ShipBuilder_currentShip_offset),
                        &SYM(ShipManager_myBlueprint_offset),
                        0 }
};
