#include "combat/combat.h"
#include "feature/feature.h"
#include "ftl/projectile.h"
#include "ftl/ship.h"
#include "hook/hook.h"
#include "inventory/weaponuse.h"
#include "patch/patchlist.h"

// ---- Hooks ----------------

// This is called very often, so there is nothing else here. The run tracker needs to know the source of
// damage and which weapons were fired even if there is no combat log.
static int checkBegin(Projectile* self, int shotclass, Collideable* other)
{
    if (RunTracker_feature.enabled) {
        shotCheckBegin(self, shotclass, other);
        weaponUseCheck(self);
    }
    return 1;
}

int Projectile_CollisionCheck_pre(Projectile* self, Collideable* other)
{
    return checkBegin(self, SHOT_PROJECTILE, other);
}

int BombProjectile_CollisionCheck_pre(Projectile* self, Collideable* other)
{
    return checkBegin(self, SHOT_BOMB, other);
}

int BeamWeapon_CollisionCheck_pre(Projectile* self, Collideable* other)
{
    return checkBegin(self, SHOT_BEAM, other);
}

int PDSFire_CollisionCheck_pre(Projectile* self, Collideable* other)
{
    return checkBegin(self, SHOT_BATTERY, other);
}

void CollisionCheck_post(Projectile* self, Collideable* other)
{
    shotCheckEnd();
}

// ---- Patch ----------------

static bool apply(addr_t base, Patch* p, PatchState* ps)
{
    return hookFunction(base,
                        Projectile_CollisionCheck,
                        Projectile_CollisionCheck_pre,
                        CollisionCheck_post) &&
        hookFunction(base,
                        BombProjectile_CollisionCheck,
                        BombProjectile_CollisionCheck_pre,
                        CollisionCheck_post) &&
        hookFunction(base,
                        BeamWeapon_CollisionCheck,
                        BeamWeapon_CollisionCheck_pre,
                        CollisionCheck_post) &&
        hookFunction(base,
                        PDSFire_CollisionCheck,
                        PDSFire_CollisionCheck_pre,
                        CollisionCheck_post);
}

Patch patch_Projectile_CollisionCheck = {
    .relevant        = AlwaysRequired,
    .apply           = apply,
    .requiredSymbols = { &SYM(Projectile_CollisionCheck),
                        &SYM(BombProjectile_CollisionCheck),
                        &SYM(BeamWeapon_CollisionCheck),
                        &SYM(PDSFire_CollisionCheck),
                        &SYM(Projectile_ownerId_offset),
                        &SYM(Projectile_selfId_offset),
                        &SYM(Projectile_damage_offset),
                        &SYM(Projectile_missed_offset),
                        &SYM(Projectile_startedDeath_offset),
                        &SYM(BombProjectile_bMissed_offset),
                        &SYM(BombProjectile_bSuperShield_offset),
                        &SYM(Ship_GetSelectedRoomId),
                        0 }
};
