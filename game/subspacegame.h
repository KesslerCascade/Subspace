#pragma once
#include <cx/container.h>
#include <cx/string.h>
#include <cx/thread.h>
#include <cx/utils/compare.h>

#include <stdbool.h>
#include <stdint.h>
#include "proto.h"

typedef uintptr_t addr_t;

typedef struct ControlState ControlState;
typedef struct SubspaceFeature SubspaceFeature;
typedef struct PatchState PatchState;
typedef struct Patch Patch;
typedef Patch* PatchSequence[];
typedef struct Symbol Symbol;

// Any extra validation that is needed for the feature
typedef bool (*featureValidate_t)(SubspaceFeature* feat, PatchState* ps);

// Try to apply the necessary patches for the feature and reutrn if it's available
typedef bool (*featurePatch_t)(SubspaceFeature* feat, void* settings, PatchState* ps);

// Enable or disable the feature at runtime
typedef bool (*featureEnable_t)(SubspaceFeature* feat, void* settings, bool enabled);

extern const int subspace_version_maj;
extern const int subspace_version_min;
extern const char* subspace_version_series;
extern const char* subspace_version_str;

typedef struct FeatureSettingsEnt {
    strref name;
    int type;   // same as control message types
    size_t off;
} FeatureSettingsEnt;

typedef struct FeatureSettingsSpec {
    size_t size;   // how much space is required for feature-specific settings (should use a sizeof)
    FeatureSettingsEnt ent[];   // null name terminated list of settings
} FeatureSettingsSpec;

typedef struct KeyBind KeyBind;

typedef struct SubspaceFeature {
    bool valid;   // has this feature been validated -- all required symbols and patches available
    bool available;   // is this feature available -- i.e. did all the necessary patches apply?
    bool enabled;   // is the feature enabled? Doesn't mean that it's active right now, just enabled

    strref name;    // name of the feature
    featureValidate_t validate;
    featurePatch_t patch;
    featureEnable_t enable;

    KeyBind* keybinds;                   // NULL terminated list of keybinds to register

    FeatureSettingsSpec* settingsspec;   // structure definiting which settings are to be received
    void* settings;                      // memory allocated for a feature-specific struct

    Patch** requiredPatches;             // patches needed for this feature to function
    Symbol* requiredSymbols[];   // other required symbols that aren't checked for during patch
                                 // sequence validation
} SubspaceFeature;

// client settings that are semt by the main process
typedef struct SubspaceGameSettings {
    uint32_t addr;
    int port;
    uint32_t cookie;     // unique ID to track game instances

    string gameDir;      // root directory where the game is located
    string gameProgram;   // name of the game executable
    string gamePath;      // full path to game executable
    string saveOverride;
    string overlay;       // package with the files of mods

    LaunchMode mode;
} SubspaceGameSettings;

typedef struct GameGlobalState {
    bool clearToStart;
    bool sendAllStats;   // resend all stats next loop
    bool waitInProgress;

    // Numeric Hull
    bool overrideHullText;
    int hull;

    // Frame Advance step in progress
    bool frameAdvStep;

    // Time Warp
    bool timeWarpActive;
    float warpFactor;
    int warpStepsLeft;   // steps still to run before the next frame is drawn

    double countStart;
    int frameCount;     // number of game logic steps processed since countStart
    int renderCount;    // number of frames rendered since countStart

    int lastFrame1s;    // number of frames processed in the previous second
    int lastRender1s;   // number of frames rendered in the previous second

    double gameTime;    // real (unpaused) time elapsed at current beacon

    // Tweaks
    bool tweaksOverrideFPS;
    bool ignoreFileDeletion;
    string saveFileOverride;       // temporary override for save file location
    bool postGameSaveNow;          // save the game at the end of the frame
    bool postGameSaveInProgress;   // we are doing the post game save right now
    bool deleteSaveOnMenu;         // delete save file on return to main menu

    // Save & Quit flag
    bool saveAndQuit;

    // Save Manager
    bool autoSaveNow;          // Create a save to archive at the end of the frame
    bool autoSaveInProgress;   // we are doing an autosave right now

    // Practice Mode
    bool practiceMode;
    bool practiceLoadSave;   // load the practice save at the end of the frame when it's safe
    string practiceSave;     // current practice save file

    // Screenshot
    bool screenshotNow;         // take a screenshot at the end of the frame
    bool screenshotNowAuto;     // take a screenshot at the end of the frame (automatic)
    bool renderingScreenshot;   // currently rendering a special frame for screenshot
} GameGlobalState;

// Game state that reflets the current context of the FTL client
typedef struct GameGlobalContext {
    bool loadingGame;
    bool creatingGame;
    bool replacingShip;   // the world's player ship may already be deleted, don't look at it
    bool loadingBossShip;
    bool inGameOverLoop;
    string curScrapSource;
    string curDamageSource;
    string curInvSource;
    string curResourceSource;
} GameGlobalContext;

extern SubspaceGameSettings settings;
extern GameGlobalState gs;
extern GameGlobalContext gc;
extern ControlState control;

int sscmain(int argc, char* argv[]);
void sscmain2(void);   // main function that runs after the game has initialized CRT
