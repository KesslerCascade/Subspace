#include "weapontraining.h"

#include "feature/timewarp.h"
#include "ftl/blueprintmanager.h"
#include "ftl/capp.h"
#include "ftl/cfps.h"
#include "ftl/commandgui.h"
#include "ftl/globals.h"
#include "ftl/graphics/csurface.h"
#include "ftl/graphics/freetype.h"
#include "ftl/projectilefactory.h"
#include "ftl/shipmanager.h"
#include "ftl/shipsystem.h"
#include "ftl/stdlib.h"
#include "input/keybinds.h"
#include "lang.h"
#include "patch/patchlist.h"

// A crew member learns from a volley as soon as the weapon has queued its projectiles, but they
// don't leave until the firing animation gets that far. If the weapon loses power in between, FTL
// deletes the projectiles. A player can do this by hand with good timing; this does it for them.
//
// The volley is canceled by updating the weapon once more while it is unpowered, within the same
// tick that queued it. That way nothing can fire it or power the weapon up again in between.

#define SKILL_MAX   3    // skill level, as in ShipSystem::iActiveManned
#define MAX_WEAPONS 16   // more than any ship has
#define MAX_SHOTS   64   // sanity limit for the number of shots in a volley

#define TRAINING_FONT    18
#define TRAINING_Y       500   // above the time warp text
#define TRAINING_MESSAGE 48    // how long to show why it stopped, 3 seconds

static WeaponSystem* trainee;   // the weapon system in training, or NULL
static string message;          // the reason why it stopped
static float messageTimer;

// What each weapon is aimed at, from before it fires
typedef struct Aim {
    size_t num;
    Pointf targets[MAX_SHOTS];

    // while the weapon has to hold its fire, the ends of its hidden target lists
    void* heldTargets;
    void* heldLastTargets;
    bool heldFireWhenReady;
} Aim;
static Aim aims[MAX_WEAPONS];

static const GL_Color trainingColor = { 0.471, 1, 0.471, 1 };
static const GL_Color warningColor  = { 1, 0.715, 0, 1 };

// ---- Weapons ----------------

typedef void (*weapon_cb_t)(WeaponSystem* ws, ProjectileFactory* pf, Aim* aim);

static void forEachWeapon(WeaponSystem* ws, weapon_cb_t func)
{
    vector* weapons        = WeaponSystem_weapons(ws);
    ProjectileFactory** pf = weapons->start;
    for (int i = 0; i < MAX_WEAPONS && pf != weapons->finish; i++, pf++) {
        if (*pf)
            func(ws, *pf, &aims[i]);
    }
}

static bool usesMissiles(ProjectileFactory* pf)
{
    return WeaponBlueprint_missiles(ProjectileFactory_blueprint(pf)) > 0;
}

static bool hasQueue(ProjectileFactory* pf)
{
    vector* queue = ProjectileFactory_queuedProjectiles(pf);
    return queue->start != queue->finish;
}

// Weapons that a player couldn't cancel right now, but maybe later
static bool mustHoldFire(WeaponSystem* ws, ProjectileFactory* pf)
{
    int bonus = ProjectileFactory_iBonusPower(pf);
    return (bonus > 0 && bonus >= ProjectileFactory_requiredPower(pf)) ||
        ShipSystem_GetLocked((ShipSystem*)ws);
}

static void clearAim(ProjectileFactory* pf)
{
    vector* targets     = ProjectileFactory_targets(pf);
    vector* lastTargets = ProjectileFactory_lastTargets(pf);

    targets->finish                     = targets->start;
    lastTargets->finish                 = lastTargets->start;
    ProjectileFactory_fireWhenReady(pf) = false;
}

// Hides the targets for the length of an update, so that the weapon has nothing to fire at
static void holdFire(ProjectileFactory* pf, Aim* aim)
{
    aim->heldTargets       = ProjectileFactory_targets(pf)->finish;
    aim->heldLastTargets   = ProjectileFactory_lastTargets(pf)->finish;
    aim->heldFireWhenReady = ProjectileFactory_fireWhenReady(pf);
    clearAim(pf);
}

static void endHoldFire(ProjectileFactory* pf, Aim* aim)
{
    // a weapon without power loses its aim, as always
    if (aim->heldTargets && ProjectileFactory_powered(pf)) {
        ProjectileFactory_targets(pf)->finish     = aim->heldTargets;
        ProjectileFactory_lastTargets(pf)->finish = aim->heldLastTargets;
        ProjectileFactory_fireWhenReady(pf)       = aim->heldFireWhenReady;
    }
    aim->heldTargets = NULL;
}

static void cancelVolley(ProjectileFactory* pf)
{
    if (!ProjectileFactory_powered(pf))
        return;   // the game does it by itself

    ProjectileFactory_powered(pf) = false;
    ProjectileFactory_Update(pf);
    ProjectileFactory_powered(pf) = true;
}

static void setTargets(vector* v, Aim* aim)
{
    // these had the same targets before, so there is room
    if ((Pointf*)v->end_of_storage - (Pointf*)v->start < (ptrdiff_t)aim->num)
        return;

    memcpy(v->start, aim->targets, aim->num * sizeof(Pointf));
    v->finish = (Pointf*)v->start + aim->num;
}

static void prepare(WeaponSystem* ws, ProjectileFactory* pf, Aim* aim)
{
    aim->num         = 0;
    aim->heldTargets = NULL;
    if (hasQueue(pf))
        return;

    if (usesMissiles(pf)) {
        clearAim(pf);
        return;
    }
    if (mustHoldFire(ws, pf)) {
        holdFire(pf, aim);
        return;
    }

    vector* targets = ProjectileFactory_targets(pf);
    size_t num      = (Pointf*)targets->finish - (Pointf*)targets->start;
    if (num <= MAX_SHOTS) {
        memcpy(aim->targets, targets->start, num * sizeof(Pointf));
        aim->num = num;
    }
}

static void fakeFire(WeaponSystem* ws, ProjectileFactory* pf, Aim* aim)
{
    endHoldFire(pf, aim);

    // a missile that is already on its way out has been paid for, so let it go
    if (!hasQueue(pf) || usesMissiles(pf))
        return;

    // Shots are queued one for each update. Queue the rest of them right now, because the first one
    // must not leave, and there is nothing to learn from an incomplete volley.
    for (int i = 0; i < MAX_SHOTS && ProjectileFactory_chargeLevel(pf) > 0; i++) {
        ProjectileFactory_Update(pf);
    }

    // this clears the targets
    cancelVolley(pf);

    // Aim at the same thing again. The number of shots of a weapon with several charges depends on
    // how many it has, so autofire has only one target for these and so does this.
    if (WeaponBlueprint_chargeLevels(ProjectileFactory_blueprint(pf)) > 1)
        aim->num = min(aim->num, 1);
    if (aim->num > 0 && ProjectileFactory_powered(pf)) {
        setTargets(ProjectileFactory_targets(pf), aim);
        setTargets(ProjectileFactory_lastTargets(pf), aim);
        ProjectileFactory_fireWhenReady(pf) = true;
    }
}

static void standDown(WeaponSystem* ws, ProjectileFactory* pf, Aim* aim)
{
    if (usesMissiles(pf)) {
        if (hasQueue(pf))
            return;
    } else if (hasQueue(pf)) {
        cancelVolley(pf);
    }

    // otherwise the next shot would be a real one
    clearAim(pf);
}

// ---- Training ----------------

static void showMessage(strref msg)
{
    strDup(&message, msg);
    messageTimer = TRAINING_MESSAGE;
}

static WeaponSystem* playerWeapons()
{
    CommandGui* gui   = theApp ? CApp_gui(theApp) : NULL;
    ShipManager* ship = gui ? CommandGui_ship(gui) : NULL;
    return ship ? ShipManager_weaponSystem(ship) : NULL;
}

static void trainingEnd(strref why)
{
    forEachWeapon(trainee, standDown);
    trainee = NULL;
    showMessage(why);
}

void weaponTrainingReset()
{
    trainee = NULL;
    strDestroy(&message);
}

void weaponTrainingToggle()
{
    WeaponSystem* ws = playerWeapons();

    if (trainee && trainee == ws) {
        trainingEnd(langGet(_S"game_weapontraining_canceled", _S"Weapon Training: Canceled!"));
    } else if (!ws) {
        showMessage(
            langGet(_S"game_weapontraining_nosystem", _S"Weapon Training: No weapon system!"));
    } else if (ShipSystem_iActiveManned(ws) >= SKILL_MAX) {
        showMessage(
            langGet(_S"game_weapontraining_maximum", _S"Weapon Training: Already at maximum!"));
    } else {
        trainee = ws;
        strDestroy(&message);
    }
}

void weaponTrainingBeginFrame(WeaponSystem* weapons)
{
    if (weapons == trainee)
        forEachWeapon(weapons, prepare);
}

void weaponTrainingEndFrame(WeaponSystem* weapons)
{
    if (weapons != trainee)
        return;

    if (ShipSystem_iActiveManned(weapons) >= SKILL_MAX)
        trainingEnd(langGet(_S"game_weapontraining_complete", _S"Weapon Training: Complete!"));
    else
        forEachWeapon(weapons, fakeFire);
}

void weaponTrainingRender()
{
    GL_Color color = trainingColor;
    strref text    = message;

    if (trainee) {
        text = langGet(_S"game_weapontraining", _S"Weapon Training");
        if (ShipSystem_iActiveManned(trainee) <= 0) {
            text  = langGet(_S"game_weapontraining_unmanned", _S"Weapon Training: Unmanned!");
            color = warningColor;
        }
    } else if (message) {
        messageTimer -= timeWarpRealSpeedFactor();
        color.a = min(messageTimer / 16, 1);
        if (messageTimer <= 0) {
            strDestroy(&message);
            return;
        }
    }

    if (strEmpty(text) || color.a <= 0)
        return;

    basic_string tmp;
    basic_string_set_str(&tmp, text);
    CSurface_GL_SetColor(color);
    easy_printCenter(TRAINING_FONT, 640, TRAINING_Y, &tmp);
    basic_string_destroy(&tmp);
}

// ---- Keybinds ----------------

static void weapontraining_key_toggle_cb(int key, int flags)
{
    weaponTrainingToggle();
}

static KeyBind WeaponTraining_keybinds[] = {
    { .name      = _S"weapontraining_toggle",
     .context   = KB_CTX_GAME,
     .flags_exc = KB_JUMPING,
     .func      = weapontraining_key_toggle_cb },
    { 0 }
};

// ---- Patching ----------------

static bool weaponTraining_Enable(SubspaceFeature* feat, void* settings, bool enabled)
{
    // after a run is over the ship may be gone already
    if (!enabled && trainee && trainee == playerWeapons())
        trainingEnd(NULL);
    if (!enabled)
        weaponTrainingReset();

    return enabled;
}

Patch* WeaponTraining_patches[] = { &patch_CommandGui_KeyDown,
                                    &patch_ShipStatus_OnRender,
                                    &patch_WeaponSystem_OnLoop,
                                    &patch_WorldManager_CreateNewGame,
                                    &patch_WorldManager_LoadGame,
                                    0 };

SubspaceFeature WeaponTraining_feature = {
    .name            = _S"WeaponTraining",
    .enable          = weaponTraining_Enable,
    .keybinds        = WeaponTraining_keybinds,
    .requiredPatches = WeaponTraining_patches,
    .requiredSymbols = { &SYM(CApp_gui_offset),
                        &SYM(CFPS_FPSControl),
                        &SYM(CFPS_SpeedFactor_offset),
                        &SYM(CSurface_GL_SetColor),
                        &SYM(freetype_easy_printCenter),
                        &SYM(ShipManager_weaponSystem_offset),
                        &SYM(WeaponSystem_weapons_offset),
                        &SYM(ShipSystem_GetLocked),
                        &SYM(ShipSystem_iActiveManned_offset),
                        &SYM(ProjectileFactory_Update),
                        &SYM(ProjectileFactory_blueprint_offset),
                        &SYM(ProjectileFactory_powered_offset),
                        &SYM(ProjectileFactory_requiredPower_offset),
                        &SYM(ProjectileFactory_iBonusPower_offset),
                        &SYM(ProjectileFactory_chargeLevel_offset),
                        &SYM(ProjectileFactory_fireWhenReady_offset),
                        &SYM(ProjectileFactory_targets_offset),
                        &SYM(ProjectileFactory_lastTargets_offset),
                        &SYM(ProjectileFactory_queuedProjectiles_offset),
                        &SYM(WeaponBlueprint_missiles_offset),
                        &SYM(WeaponBlueprint_chargeLevels_offset),
                        0 }
};
