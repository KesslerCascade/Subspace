#include "logspec.h"
#include <cx/container.h>
#include <cx/string.h>
#include <cx/utils.h>

// The columns of CSV files come in this order
static LogEntSpec* specs[] = {
    // run log
    &Log_Scrap,
    &Log_Victory,
    &Log_Defeat,
    &Log_Abandon,
    &Log_HullDamage,
    &Log_Jump,
    &Log_Wait,
    &Log_Event,
    &Log_Sector,
    &Log_Ship,
    &Log_Escape,
    &Log_Start,
    &Log_InvAdd,
    &Log_InvMove,
    &Log_InvRemove,
    &Log_Resource,
    &Log_InvValue,
    &Log_InvUse,
    &Log_SystemAdd,
    &Log_SystemRemove,
    &Log_Upgrade,
    &Log_CrewHire,
    &Log_CrewAdd,
    &Log_CrewRemove,
    &Log_CrewRename,
    &Log_Store,

    // combat log
    &Log_FightStart,
    &Log_FightEnd,
    &Log_Shoot,
    &Log_ShotEnd,
    &Log_Hit,
    &Log_CrewHit,
    &Log_Shields,
    &Log_System,
    &Log_Power,
    &Log_Cloak,
    &Log_Battery,
    &Log_Hack,
    &Log_MindControl,
    &Log_Teleport,
    &Log_Drone,
    &Log_RoomFire,
    &Log_Breach,
    &Log_Crew,
    &Log_CrewHealth,
    &Log_CrewDeath,
};

static hashtable spechash;

static LazyInitState specinitstate;
static void specinit(void* dummy)
{
    htInit(&spechash, string, ptr, 64);
    for (int i = 0; i < sizeof(specs) / sizeof(specs[0]); i++)
        htInsert(&spechash, strref, (strref)specs[i]->id, ptr, specs[i]);
}

LogEntSpec** logSpecList(_Out_ int32* count)
{
    *count = sizeof(specs) / sizeof(specs[0]);
    return specs;
}

_Ret_maybenull_ LogEntSpec* logSpecFind(_In_opt_ strref id)
{
    lazyInit(&specinitstate, specinit, NULL);

    LogEntSpec* spec = NULL;
    htFind(spechash, strref, id, ptr, &spec);
    return spec;
}
