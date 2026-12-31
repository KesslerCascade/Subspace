#include "ftl/stdlib.h"

#include <cx/format.h>
#include <math.h>
#include "timewarp.h"

#include "feature/feature.h"
#include "feature/tweaks.h"
#include "ftl/capp.h"
#include "ftl/cfps.h"
#include "ftl/globals.h"
#include "ftl/graphics/csurface.h"
#include "ftl/graphics/freetype.h"
#include "input/keybinds.h"
#include "patch/patchlist.h"
#include "control.h"
#include "lang.h"
#include "subspacegame.h"

static double frameStart;   // when the first step of the current frame began
static float stepFactor;    // speed factor of each step in this frame
static float realFactor;    // speed factor of the whole frame in real time
static double stepsDue;     // part of a step left over from earlier frames, negative when ahead

static float colorTimer     = 0;
static float animationTimer = 0;
static float fadeTimer      = 16;

static bool firstTap = false;

static const GL_Color warpTextColors[2] = {
    { 1, 0.715, 0, 1   },
    { 1, 0.898, 0, 0.9 }
};

#define MAX_WARP_FACTOR 64
#define MIN_WARP_FACTOR 0.125

#define MAX_STEP     (16.f / 60.f)   // Steps are as long as a frame at 60 FPS and never longer, even if
                                     // there isn't time for all of them. With longer ones the game plays out
                                     // differently: projectiles can miss the shields.
#define MAX_FRAME_MS 50.             // most time to make up for in one frame
#define MAX_STEPS_MS 28.             // most time to spend on the steps of one frame, which leaves
                                     // enough to draw it at 30 FPS

#define TIMEWARP_FONT         24
#define TIMEWARP_CHEVRON_FONT 18

// ---- Control interface ----------------

// update all the necessary variables for the current warp rate
static void doTheTimeWarpAgain()
{
    CommandGui* gui = CApp_gui(theApp);

    // unpause if a time warp key was pressed while paused
    if (CommandGui_IsPaused(gui)) {
        CommandGui_SetPaused(gui, 0, 0);
    }

    // the last frame began one frame ago, as far as the warp is concerned
    frameStart       = CFPS_GetTime(FPSControl) - g_TargetFrameTimeMS;
    gs.warpStepsLeft = 0;
    stepsDue         = 0.5;   // in the middle, so that small differences between frames don't matter
}

bool timeWarpBegin()
{
    if (!TimeWarp_feature.enabled)
        return false;
    if (gs.timeWarpActive)
        return true;

    gs.timeWarpActive = true;
    gs.warpFactor     = 1;
    fadeTimer         = 0;
    doTheTimeWarpAgain();
    return true;
}

bool timeWarpIncrease()
{
    TimeWarpSettings* settings = TimeWarp_feature.settings;

    // special case: double tap set to 2x means we have to check before initiating the warp
    if (settings->doubletap == 2 && !gs.timeWarpActive && !firstTap) {
        firstTap = true;
        return false;
    }

    if (!timeWarpBegin())
        return false;

    if (settings->doubletap != 0 && gs.warpFactor * 2 + 0.01 >= settings->doubletap && !firstTap) {
        firstTap = true;
        return false;
    }

    firstTap = false;

    float oldfactor = gs.warpFactor;
    gs.warpFactor   = min(min(gs.warpFactor * 2, MAX_WARP_FACTOR), settings->maxwarp);
    doTheTimeWarpAgain();

    if (gs.warpFactor > 0.99 && gs.warpFactor < 1.01)
        timeWarpEnd();

    if (fadeTimer > 16)
        fadeTimer = 2;

    return (gs.warpFactor > oldfactor);
}

bool timeWarpDecrease()
{
    TimeWarpSettings* settings = TimeWarp_feature.settings;
    if (!settings->allowslowmo && (!gs.timeWarpActive || gs.warpFactor / 2 < 0.99)) {
        return false;
    }

    if (!timeWarpBegin())
        return false;

    firstTap = false;

    float oldfactor = gs.warpFactor;
    gs.warpFactor   = max(gs.warpFactor / 2, MIN_WARP_FACTOR);
    doTheTimeWarpAgain();

    if (gs.warpFactor > 0.99 && gs.warpFactor < 1.01)
        timeWarpEnd();

    if (fadeTimer > 16)
        fadeTimer = 2;

    return (gs.warpFactor < oldfactor);
}

void timeWarpEnd()
{
    if (!gs.timeWarpActive)
        return;

    gs.timeWarpActive = false;
    gs.warpFactor     = 1;
    fadeTimer         = 0;
    firstTap          = false;
}

// ---- Warp implementation ----------------

// Warps faster than normal time run several steps of game logic for each frame that is drawn. The
// steps happen within one pass of FTL's main loop, so its frame limiter and vsync only ever wait for
// the drawn frame.

// Called at the start of every step; returns the speed factor to use for it
float timeWarpAdjustSpeedFactor(float orig)
{
    if (gs.warpFactor <= 1)
        return orig * gs.warpFactor;

    if (gs.warpStepsLeft == 0) {
        // first step of a frame, plan it from how long the previous one took or should have taken
        double now     = CFPS_GetTime(FPSControl);
        double elapsed = tweaksUseFixedStep() ? g_TargetFrameTimeMS :
                                                clamp(now - frameStart, 0, MAX_FRAME_MS);
        frameStart     = now;
        realFactor     = elapsed * CFPS_SPEED_PER_MS;

        stepFactor = MAX_STEP;
        if (tweaksUseFixedStep()) {
            // the same steps as without the warp, but in halves when those are too long
            stepFactor = realFactor > MAX_STEP * 1.001f ? realFactor / 2 : realFactor;
        }

        // what doesn't fill a step is left for the next frame
        stepsDue += (double)realFactor * gs.warpFactor / stepFactor;
        gs.warpStepsLeft = max((int)stepsDue, 1);
        stepsDue -= gs.warpStepsLeft;

        if (stepsDue < -1) {
            // Every frame has a step, even a short one. It is only made shorter when the game is a
            // whole step ahead already, at a high frame rate and a low warp.
            stepFactor *= stepsDue + 2;
            stepsDue = -1;
        }
    }

    return stepFactor;
}

// Called at the end of every step; returns whether to run another one before drawing
bool timeWarpNextStep()
{
    if (gs.warpStepsLeft == 0)
        return false;

    // Stop early if something ended the time warp or paused the game, or if this computer can't keep
    // up: then the game is slower than the warp factor, but still responds.
    gs.warpStepsLeft--;
    if (!gs.timeWarpActive || CommandGui_IsPaused(CApp_gui(theApp)) ||
        CFPS_GetTime(FPSControl) - frameStart >= MAX_STEPS_MS)
        gs.warpStepsLeft = 0;

    if (gs.warpStepsLeft > 0)
        return true;

    // what is animated while drawing goes by real time
    CFPS_SpeedFactor(FPSControl) = realFactor;
    return false;
}

float timeWarpRealSpeedFactor()
{
    float factor = CFPS_SpeedFactor(FPSControl);
    return (gs.timeWarpActive && gs.warpFactor < 1) ? factor / gs.warpFactor : factor;
}

void timeWarpBeginFrame(CommandGui* gui)
{
    if (gs.timeWarpActive || fadeTimer < 16) {
        // time warp always ends when the game is paused
        if (CommandGui_IsPaused(gui)) {
            timeWarpEnd();
            fadeTimer = 16;   // and instantly hide the text so it doesn't overlap with "Paused"
        }
    }
}

#define lerp(a, b, t) ((a) * (1 - (t)) + (b) * (t))
void timeWarpRender()
{
    if (gs.timeWarpActive || fadeTimer < 16) {
        float speedFactorReal = timeWarpRealSpeedFactor();

        if (gs.timeWarpActive)   // animation takes warp factor into account!
            animationTimer += speedFactorReal * gs.warpFactor;

        colorTimer += speedFactorReal;
        fadeTimer += speedFactorReal;

        GL_Color textcolor;
        float abounce = ftl_sin(colorTimer / 32 * 3.1415) / 2 + 1;
        textcolor.r   = lerp(warpTextColors[0].r, warpTextColors[1].r, abounce);
        textcolor.g   = lerp(warpTextColors[0].g, warpTextColors[1].g, abounce);
        textcolor.b   = lerp(warpTextColors[0].b, warpTextColors[1].b, abounce);
        textcolor.a   = lerp(warpTextColors[0].a, warpTextColors[1].a, abounce);

        float fade = 1;
        if (gs.timeWarpActive) {
            if (fadeTimer < 2)
                fade = fadeTimer / 2;
            else if (fadeTimer < 18)
                fade = 1;
            else if (fadeTimer < 82)
                fade = ((82 - fadeTimer) / 427) + 0.85;
            else
                textcolor.a = 0.85;
        } else {
            textcolor.a = max(1 - (fadeTimer / 16), 0);
        }
        textcolor.a *= fade;

        string text = 0;
        if (gs.timeWarpActive)
            strFormat(&text,
                      langGet(_S"game_timewarp", _S"Time Warp: ${float}x"),
                      stvar(float32, gs.warpFactor));
        else
            strDup(&text, langGet(_S"game_timewarp_canceled", _S"Time Warp: Canceled!"));

        basic_string tmp;
        basic_string_set_str(&tmp, text);
        strDestroy(&text);
        CSurface_GL_SetColor(textcolor);
        easy_printCenter(TIMEWARP_FONT, 640, 535, &tmp);
        basic_string_destroy(&tmp);

        const char* animtext = "> ";

        basic_string_set(&tmp, animtext);
        Pointf atsz = easy_measurePrintLines(TIMEWARP_CHEVRON_FONT, 0, 0, 1000, &tmp);
        basic_string_destroy(&tmp);

        while (animationTimer > 32)   // 2 second cycle
            animationTimer -= 32;

        basic_string_set(&tmp, animtext);
        CSurface_GL_SetColor(textcolor);
        float axs = 640 - atsz.x * 9.5 / 2;
        float ay  = 570;
        for (int i = 0; i < 7; i++) {
            easy_print(TIMEWARP_CHEVRON_FONT,
                       axs + atsz.x * (i + 1) + (animationTimer / 32 * atsz.x),
                       ay,
                       &tmp);
        }

        GL_Color sidecolor = textcolor;
        sidecolor.a        = textcolor.a * animationTimer / 32;
        CSurface_GL_SetColor(sidecolor);
        easy_print(TIMEWARP_CHEVRON_FONT, axs + (animationTimer / 32 * atsz.x), ay, &tmp);

        sidecolor.a = textcolor.a * (32 - animationTimer) / 32;
        CSurface_GL_SetColor(sidecolor);
        easy_print(TIMEWARP_CHEVRON_FONT,
                   axs + atsz.x * 8 + (animationTimer / 32 * atsz.x),
                   ay,
                   &tmp);
        basic_string_destroy(&tmp);
    }
}

// ---- Keybinds ----------------

static void timewarp_key_increase_cb(int key, int flags)
{
    timeWarpIncrease();
}

static void timewarp_key_decrease_cb(int key, int flags)
{
    timeWarpDecrease();
}

static void timewarp_key_cancel_cb(int key, int flags)
{
    timeWarpEnd();
}

static KeyBind TimeWarp_keybinds[] = {
    { .name      = _S"timewarp_increase",
     .context   = KB_CTX_GAME,
     .flags_exc = KB_JUMPING,
     .func      = timewarp_key_increase_cb },
    { .name      = _S"timewarp_decrease",
     .context   = KB_CTX_GAME,
     .flags_exc = KB_JUMPING,
     .func      = timewarp_key_decrease_cb },
    { .name      = _S"timewarp_cancel",
     .context   = KB_CTX_GAME,
     .flags_exc = KB_JUMPING | KB_PAUSED,
     .func      = timewarp_key_cancel_cb },
    { 0 }
};

// ---- Patching ----------------

static bool timeWarp_Patch(SubspaceFeature* feat, void* settings, PatchState* ps)
{
    return true;
}

static bool timeWarp_Enable(SubspaceFeature* feat, void* settings, bool enabled)
{
    if (!enabled)
        timeWarpEnd();

    return enabled;
}

Patch* TimeWarp_patches[] = {
    &patch_CApp_OnLoop,
    &patch_CFPS_OnLoop,
    &patch_CFPS_TargetFrameTime,
    &patch_CommandGui_KeyDown,
    &patch_CommandGui_OnLoop,
    &patch_ShipStatus_OnRender,
    &patch_CApp_OnRender,
    0
};

FeatureSettingsSpec TimeWarp_spec = {
    .size = sizeof(TimeWarpSettings),
    .ent  = { { .name = _S"maxwarp", .type = CF_INT, .off = offsetof(TimeWarpSettings, maxwarp) },
             { .name = _S"allowslowmo",
                .type = CF_BOOL,
                .off  = offsetof(TimeWarpSettings, allowslowmo) },
             { .name = _S"doubletap", .type = CF_INT, .off = offsetof(TimeWarpSettings, doubletap) },
             { 0 } }
};

SubspaceFeature TimeWarp_feature = {
    .name            = _S"TimeWarp",
    .patch           = timeWarp_Patch,
    .enable          = timeWarp_Enable,
    .keybinds        = TimeWarp_keybinds,
    .settingsspec    = &TimeWarp_spec,
    .requiredPatches = TimeWarp_patches,
    .requiredSymbols = { &SYM(CFPS_FPSControl),
                        &SYM(CFPS_GetTime),
                        &SYM(CFPS_fps_offset),
                        &SYM(CFPS_SpeedFactor_offset),
                        &SYM(CSurface_GL_SetColor),
                        &SYM(freetype_easy_print),
                        &SYM(freetype_easy_printCenter),
                        &SYM(freetype_easy_measurePrintLines),
                        &SYM(CommandGui_IsPaused),
                        &SYM(CommandGui_SetPaused),
                        &SYM(CApp_gui_offset),
                        &SYM(crt_sin),
                        &SYM(crt_snprintf),
                        0 }
};
