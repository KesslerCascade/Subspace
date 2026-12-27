#include "logspec.h"
#include <cx/container.h>
#include <cx/string.h>
#include <cx/utils.h>

static hashtable spechash;

static LazyInitState specinitstate;
static void addspec(LogEntSpec* spec)
{
    htInsert(&spechash, strref, (strref)spec->id, ptr, spec);
}

static void specinit(void* dummy)
{
    htInit(&spechash, string, ptr, 64);
    addspec(&Log_Scrap);
    addspec(&Log_Victory);
    addspec(&Log_Defeat);
    addspec(&Log_Abandon);
    addspec(&Log_HullDamage);
    addspec(&Log_Jump);
    addspec(&Log_Wait);
    addspec(&Log_Event);
    addspec(&Log_Sector);
    addspec(&Log_Ship);
    addspec(&Log_Start);
    addspec(&Log_InvAdd);
    addspec(&Log_InvMove);
    addspec(&Log_InvRemove);
    addspec(&Log_Resource);
    addspec(&Log_InvValue);
    addspec(&Log_SystemAdd);
    addspec(&Log_SystemRemove);
    addspec(&Log_Upgrade);
    addspec(&Log_CrewHire);
    addspec(&Log_CrewAdd);
    addspec(&Log_CrewRemove);
    addspec(&Log_CrewRename);
    addspec(&Log_Store);

    // combat log
    addspec(&Log_FightStart);
    addspec(&Log_FightEnd);
    addspec(&Log_Shoot);
    addspec(&Log_ShotEnd);
    addspec(&Log_Hit);
    addspec(&Log_CrewHit);
    addspec(&Log_Shields);
    addspec(&Log_System);
    addspec(&Log_Power);
    addspec(&Log_Cloak);
    addspec(&Log_Battery);
    addspec(&Log_Hack);
    addspec(&Log_MindControl);
    addspec(&Log_Teleport);
    addspec(&Log_Drone);
    addspec(&Log_RoomFire);
    addspec(&Log_Breach);
    addspec(&Log_Crew);
    addspec(&Log_CrewHealth);
    addspec(&Log_CrewDeath);
}

_Ret_maybenull_ LogEntSpec* logSpecFind(_In_opt_ strref id)
{
    lazyInit(&specinitstate, specinit, NULL);

    LogEntSpec* spec = NULL;
    htFind(spechash, strref, id, ptr, &spec);
    return spec;
}
