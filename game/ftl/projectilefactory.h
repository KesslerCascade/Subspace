#pragma once

#include "ftl/ftl.h"
#include "ftl/struct.h"
#include "hook/function.h"

// FTL functions & wrappers below

typedef void (*FUNCTYPE(ProjectileFactory_Update))(ProjectileFactory* self);
DECLFUNC(ProjectileFactory_Update);
#define ProjectileFactory_Update(self) FCALL(ftlbase, ProjectileFactory_Update, self)

// only for finding the members below
DECLSYM(ProjectileFactory_ClearAiming);
extern DisasmTrace ProjectileFactory_ClearAiming_trace;
DECLSYM(ProjectileFactory_ClearProjectiles);

DECLSYM(ProjectileFactory_blueprint_offset);
#define ProjectileFactory_blueprint(pf) \
    (MEMBER(ftlbase, ProjectileFactory, pf, WeaponBlueprint*, blueprint))

DECLSYM(ProjectileFactory_powered_offset);
#define ProjectileFactory_powered(pf) MEMBER(ftlbase, ProjectileFactory, pf, bool, powered)

DECLSYM(ProjectileFactory_requiredPower_offset);
#define ProjectileFactory_requiredPower(pf) MEMBER(ftlbase, ProjectileFactory, pf, int, requiredPower)

DECLSYM(ProjectileFactory_iBonusPower_offset);
// the part of requiredPower that comes from Zoltans
#define ProjectileFactory_iBonusPower(pf) MEMBER(ftlbase, ProjectileFactory, pf, int, iBonusPower)

DECLSYM(ProjectileFactory_chargeLevel_offset);
// charges that are ready to fire
#define ProjectileFactory_chargeLevel(pf) MEMBER(ftlbase, ProjectileFactory, pf, int, chargeLevel)

DECLSYM(ProjectileFactory_fireWhenReady_offset);
#define ProjectileFactory_fireWhenReady(pf) MEMBER(ftlbase, ProjectileFactory, pf, bool, fireWhenReady)

DECLSYM(ProjectileFactory_targets_offset);
// vector<Pointf>, what this volley still has to be fired at
#define ProjectileFactory_targets(pf) \
    (&MEMBER(ftlbase, ProjectileFactory, pf, vector, targets))

DECLSYM(ProjectileFactory_lastTargets_offset);
// vector<Pointf>, the whole volley, for autofire to repeat
#define ProjectileFactory_lastTargets(pf) \
    (&MEMBER(ftlbase, ProjectileFactory, pf, vector, lastTargets))

DECLSYM(ProjectileFactory_queuedProjectiles_offset);
// vector<Projectile*>, fired, and waiting for the animation
#define ProjectileFactory_queuedProjectiles(pf) \
    (&MEMBER(ftlbase, ProjectileFactory, pf, vector, queuedProjectiles))
