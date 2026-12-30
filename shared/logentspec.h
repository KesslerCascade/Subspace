#pragma once

#include <stdint.h>
#include <stdbool.h>

#define LOG_MAX_PARAMS 8
typedef enum LogParamEnum {
    LP_NONE = 0,
    LP_INT,
    LP_STRING,
    LP_BOOL,   // an int that is 0 or 1
    LP_SHIP,   // an int, 0 for the player's ship and 1 for the enemy's
} LogParamEnum;

typedef struct LogEntSpec {
    const char* id;
    bool combat;         // belongs to the combat log
    bool hiddenEnemy;    // the player may not be able to see it if the first parameter, a ship, is the
                         // enemy's
    int numParams;
    int priority;
    LogParamEnum paramTypes[LOG_MAX_PARAMS];
    const char* paramNames[LOG_MAX_PARAMS];
} LogEntSpec;

extern LogEntSpec Log_Scrap;
extern LogEntSpec Log_Victory;
extern LogEntSpec Log_Defeat;
extern LogEntSpec Log_Abandon;
extern LogEntSpec Log_HullDamage;
extern LogEntSpec Log_Jump;
extern LogEntSpec Log_Wait;
extern LogEntSpec Log_Sector;
extern LogEntSpec Log_Event;
extern LogEntSpec Log_Ship;
extern LogEntSpec Log_Escape;
extern LogEntSpec Log_Start;
extern LogEntSpec Log_InvAdd;
extern LogEntSpec Log_InvMove;
extern LogEntSpec Log_InvRemove;
extern LogEntSpec Log_Resource;
extern LogEntSpec Log_InvValue;
extern LogEntSpec Log_InvUse;
extern LogEntSpec Log_SystemAdd;
extern LogEntSpec Log_SystemRemove;
extern LogEntSpec Log_Upgrade;
extern LogEntSpec Log_CrewHire;
extern LogEntSpec Log_CrewAdd;
extern LogEntSpec Log_CrewRemove;
extern LogEntSpec Log_CrewRename;
extern LogEntSpec Log_Store;

// Combat log

extern LogEntSpec Log_FightStart;
extern LogEntSpec Log_FightEnd;
extern LogEntSpec Log_Shoot;
extern LogEntSpec Log_ShotEnd;
extern LogEntSpec Log_Hit;
extern LogEntSpec Log_CrewHit;
extern LogEntSpec Log_Shields;
extern LogEntSpec Log_System;
extern LogEntSpec Log_Power;
extern LogEntSpec Log_Cloak;
extern LogEntSpec Log_Battery;
extern LogEntSpec Log_Hack;
extern LogEntSpec Log_MindControl;
extern LogEntSpec Log_Teleport;
extern LogEntSpec Log_Drone;
extern LogEntSpec Log_RoomFire;
extern LogEntSpec Log_Breach;
extern LogEntSpec Log_Crew;
extern LogEntSpec Log_CrewHealth;
extern LogEntSpec Log_CrewDeath;
