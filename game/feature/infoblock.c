#include "control.h"

#include <cx/format.h>

#include "ftl/stdlib.h"

#include "feature/feature.h"
#include "feature/screenshot.h"
#include "feature/seededruns.h"
#include "feature/timewarp.h"
#include "ftl/capp.h"
#include "ftl/globals.h"
#include "ftl/graphics/colors.h"
#include "ftl/graphics/csurface.h"
#include "ftl/graphics/freetype.h"
#include "ftl/misc.h"
#include "ftl/starmap.h"
#include "ftl/struct.h"
#include "ftl/textlibrary.h"
#include "ftl/worldmanager.h"
#include "lang.h"
#include "patch/patchlist.h"
#include "infoblock.h"

#define INFOBLOCK_FONT 6

void infoBlockRender(void)
{
    InfoBlockSettings* settings = (InfoBlockSettings*)InfoBlock_feature.settings;

    if (screenshotHideInfoBlock())
        return;

    char buf[128];
    string text = 0;
    basic_string tmp;
    Pointf sz;
    float x    = 1280 - 5;
    float y    = 5;
    float colw = 0;
    int nrows  = 0;

    CSurface_GL_SetColor(COLOR_WHITE);

    for (int i = 0; i < 5; i++) {
        if (settings->ssver == i) {
#ifdef _DEBUG
            snprintf(buf, sizeof(buf), "Subspace %s (DEBUG BUILD)", subspace_version_str);
#else
            snprintf(buf, sizeof(buf), "Subspace %s", subspace_version_str);
#endif
            basic_string_set(&tmp, buf);
            sz   = easy_measurePrintLines(INFOBLOCK_FONT, 0, 0, 999, &tmp);
            colw = max(colw, sz.x);
            sz   = easy_printRightAlign(INFOBLOCK_FONT, x, y, &tmp);
            y    = sz.y;
            nrows++;
            basic_string_destroy(&tmp);
        }

        if (settings->ftlver == i) {
            snprintf(buf,
                     sizeof(buf),
                     "FTL %d.%d.%d",
                     g_version_major,
                     g_version_minor,
                     g_version_rev);
            basic_string_set(&tmp, buf);
            sz   = easy_measurePrintLines(INFOBLOCK_FONT, 0, 0, 999, &tmp);
            colw = max(colw, sz.x);
            sz   = easy_printRightAlign(INFOBLOCK_FONT, x, y, &tmp);
            y    = sz.y;
            nrows++;
            basic_string_destroy(&tmp);
        }

        if (settings->fps == i) {
            // if we're time warping, the calculated FPS will include dummy frames that aren't
            // actually rendered
            if (TimeWarp_feature.enabled && gs.timeWarpActive && gs.warpFactor > 1) {
                strFormat(&text,
                          langGet(_S"game_fps_warp", _S"FPS: ${int} (${int})"),
                          stvar(int32, gs.lastRender1s),
                          stvar(int32, gs.lastFrame1s));
            } else {
                strFormat(&text,
                          langGet(_S"game_fps", _S"FPS: ${int}"),
                          stvar(int32, gs.lastRender1s));
            }
            basic_string_set_str(&tmp, text);
            sz   = easy_measurePrintLines(INFOBLOCK_FONT, 0, 0, 999, &tmp);
            colw = max(colw, sz.x);
            sz   = easy_printRightAlign(INFOBLOCK_FONT, x, y, &tmp);
            y    = sz.y;
            nrows++;
            basic_string_destroy(&tmp);
        }

        if (settings->sector == i) {
            WorldManager* world = CApp_world(theApp);
            int secnum          = WorldManager_worldLevel(world) + 1;
            TextString* secname =
                Sector_description_shortName(StarMap_currentSector(WorldManager_starMap(world)));

            basic_string_reset(&tmp);
            GetText(&secname->data, &tmp);

            snprintf(buf, sizeof(buf), "%d - %s", secnum, tmp.buf);
            basic_string_destroy(&tmp);

            basic_string_set(&tmp, buf);
            sz   = easy_measurePrintLines(INFOBLOCK_FONT, 0, 0, 999, &tmp);
            colw = max(colw, sz.x);
            sz   = easy_printRightAlign(INFOBLOCK_FONT, x, y, &tmp);
            y    = sz.y;
            nrows++;
            basic_string_destroy(&tmp);
        }

        if (settings->seed == i) {
            StarMap* map = WorldManager_starMap(CApp_world(theApp));
            seededRunFormatSeed(&text, StarMap_sectorMapSeed(map), seededRunActive());
            basic_string_set_str(&tmp, text);
            sz   = easy_measurePrintLines(INFOBLOCK_FONT, 0, 0, 999, &tmp);
            colw = max(colw, sz.x);
            sz   = easy_printRightAlign(INFOBLOCK_FONT, x, y, &tmp);
            y    = sz.y;
            nrows++;
            basic_string_destroy(&tmp);
        }

        if (nrows % 3 == 0) {
            // only 3 rows can fit above the target box; if we have more, need to spill over into a
            // new column
            x -= colw + 20;
            colw = 0;
            y    = 5;
        }
    }

    strDestroy(&text);
}

// ---- Patching ----------------

Patch* InfoBlock_patches[] = { &patch_FTLButton_OnRender,
                               &patch_TextLibrary_GetText,
                               &patch_CApp_OnRender,
                               0 };

FeatureSettingsSpec InfoBlock_spec = {
    .size = sizeof(InfoBlockSettings),
    .ent  = { { .name = _S"ssver", .type = CF_INT, .off = offsetof(InfoBlockSettings, ssver) },
             { .name = _S"ftlver", .type = CF_INT, .off = offsetof(InfoBlockSettings, ftlver) },
             { .name = _S"fps", .type = CF_INT, .off = offsetof(InfoBlockSettings, fps) },
             { .name = _S"sector", .type = CF_INT, .off = offsetof(InfoBlockSettings, sector) },
             { .name = _S"seed", .type = CF_INT, .off = offsetof(InfoBlockSettings, seed) },
             { 0 } },
};

SubspaceFeature InfoBlock_feature = {
    .name            = _S"InfoBlock",
    .settingsspec    = &InfoBlock_spec,
    .requiredPatches = InfoBlock_patches,
    .requiredSymbols = { &SYM(freetype_easy_printRightAlign),
                        &SYM(freetype_easy_measurePrintLines),
                        &SYM(CSurface_GL_SetColor),
                        &SYM(version_major),
                        &SYM(version_minor),
                        &SYM(version_rev),
                        &SYM(CApp_world_offset),
                        &SYM(WorldManager_starMap_offset),
                        &SYM(WorldManager_starMap_worldLevel_offset),
                        &SYM(Sector_description_shortName_offset),
                        &SYM(StarMap_currentSector_offset),
                        &SYM(StarMap_sectorMapSeed_offset),
                        0 }
};
