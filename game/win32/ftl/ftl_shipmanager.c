#include "ftl/cfps.h"
#include "ftl/commandgui.h"
#include "ftl/dronesystem.h"
#include "ftl/equipment.h"
#include "ftl/hackingsystem.h"
#include "ftl/ship.h"
#include "ftl/shipmanager.h"
#include "ftl/shipstatus.h"
#include "ftl/shipsystem.h"
#include "ftl/weaponsystem.h"
#include "ftl/worldmanager.h"
#include "hook/disasmtrace.h"

INITWRAP(ShipManager_DamageHull);
Symbol SYM(ShipManager_DamageHull) = {
    SYMNAME("ShipManager::DamageHull"),
    .find = { { .type = SYMBOL_FIND_DISASM, .disasm = &CommandGui_RunCommand_HULL_trace },
             { .type = SYMBOL_FIND_EXPORT, .name = "_ZN11ShipManager10DamageHullEib" },
             { 0 } }
};
FuncInfo FUNCINFO(ShipManager_DamageHull) = {
    .nargs   = 3,
    .stdcall = true,
    .args    = { { 4, ARG_PTR, REG_ECX, false }, { 4, ARG_INT, 0, true }, { 4, ARG_INT, 0, true } }
};

INITWRAP(ShipManager_GetIsJumping);
Symbol SYM(ShipManager_GetIsJumping) = {
    SYMNAME("ShipManager::GetIsJumping"),
    .find = { { .type = SYMBOL_FIND_DISASM, .disasm = &CommandGui_SpaceBar_trace },
             { .type = SYMBOL_FIND_EXPORT, .name = "_ZN11ShipManager12GetIsJumpingEv" },
             { 0 } }
};
FuncInfo FUNCINFO(ShipManager_GetIsJumping) = { .nargs   = 1,
                                                .stdcall = true,
                                                .args    = { { 4, ARG_PTR, REG_ECX, false } } };

DisasmTrace ShipManager_DamageHull_trace = {
    .c    = DTRACE_ADDR,
    .csym = &SYM(ShipManager_DamageHull),
    .ops  = { { DT_OP(SKIP), .imin = 5, .imax = 15 },
             { I_MOV,
                .argf   = { 0, ARG_REG },
                .args   = { { 0 }, { REG_ECX } },
                .argcap = { DT_CAPTURE1 } },   // capture reg this pointer is saved in
              { DT_OP(SKIP), .imin = 6, .imax = 12 },
             { I_MOVZX },
             { I_CMP },
             { DT_OP(JMP) },   // follow whichever conditional jump is used
              { I_LEA,
                .argf   = { ARG_REG, ARG_REG },
                .args   = { { REG_ECX } },
                .argcap = { 0, DT_MATCH1 },
                .argout = { 0, DT_OUT_SYM1 } },   // offset of Ship within ShipManager
              { DT_OP(SKIP), .imin = 0, .imax = 6 },
             { I_CALL, .argout = { DT_OUT_SYM2 } },
             { DT_OP(FINISH) } },
    .out  = { &SYM(ShipManager_ship_offset), &SYM(Ship_DamageHull) }
};

Symbol SYM(ShipManager_ship_offset) = {
    SYMNAME("ShipManager->ship"),
    .find = { { .type = SYMBOL_FIND_DISASM, .disasm = &ShipManager_DamageHull_trace }, { 0 } }
};

Symbol SYM(ShipManager_bJumping_offset) = {
    SYMNAME("ShipManager->bJumping"),
    .find = { { .type = SYMBOL_FIND_DISASM, .disasm = &CommandGui_SpaceBar_trace },
             { .type = SYMBOL_FIND_DISASM, .disasm = &ShipManager_ExportShip_trace },
             { 0 } }
};

Symbol SYM(ShipManager_bDestroyed_offset) = {
    SYMNAME("ShipManager->bDestroyed"),
    .find = { { .type = SYMBOL_FIND_DISASM, .disasm = &CommandGui_CheckGameOver_trace },
             { .type = SYMBOL_FIND_DISASM, .disasm = &CommandGui_CheckGameOver_trace_2 },
             { 0 } }
};

Symbol SYM(ShipManager_OnInit) = {
    SYMNAME("ShipManager::OnInit"),
    .find = { { .type = SYMBOL_FIND_DISASM, .disasm = &CompleteShip_OnInit_trace }, { 0 } }
};

DisasmTrace ShipManager_OnInit_trace = {
    .c    = DTRACE_ADDR,
    .csym = &SYM(ShipManager_OnInit),
    .ops  = { { DT_OP(SKIP), .imin = 5, .imax = 15 },
             { I_LEA,
                .argf   = { 0, ARG_REG },
                .args   = { { 0 }, { REG_ECX } },
                .argout = { 0, DT_OUT_SYM1 } },
             { DT_OP(FINISH) } },
    .out  = { &SYM(ShipManager_myBlueprint_offset) }
};

Symbol SYM(ShipManager_currentScrap_offset) = {
    SYMNAME("ShipManager->currentScrap"),
    .find = { { .type = SYMBOL_FIND_DISASM, .disasm = &ShipStatus_LinkShip_trace_v1 },
             { .type = SYMBOL_FIND_DISASM, .disasm = &ShipStatus_LinkShip_trace_v2 },
             { 0 } }
};

Symbol SYM(ShipManager_myBlueprint_offset) = {
    SYMNAME("ShipManager->myBlueprint"),
    .find = { { .type = SYMBOL_FIND_DISASM, .disasm = &ShipManager_OnInit_trace }, { 0 } }
};

// offset within the embedded ShipBlueprint structure
Symbol SYM(ShipManager_myBlueprint_name_offset) = {
    SYMNAME("ShipManager->myBlueprint->name"),
    .find = { { .type = SYMBOL_FIND_DISASM, .disasm = &WorldManager_StartGame_trace }, { 0 } }
};

// offset within the embedded ShipBlueprint structure
Symbol SYM(ShipManager_myBlueprint_blueprintName_offset) = {
    SYMNAME("ShipManager->myBlueprint->blueprintName"),
    .find = { { .type = SYMBOL_FIND_DISASM, .disasm = &ShipStatus_LinkShip_trace_v1 },
             { .type = SYMBOL_FIND_DISASM, .disasm = &ShipStatus_LinkShip_trace_v2 },
             { 0 } }
};

INITWRAP(ShipManager_GetDroneCount);
Symbol SYM(ShipManager_GetDroneCount) = {
    SYMNAME("ShipManager::GetDroneCount"),
    .find = { { .type = SYMBOL_FIND_DISASM, .disasm = &ShipStatus_LinkShip_trace_v1 },
             { .type = SYMBOL_FIND_DISASM, .disasm = &ShipStatus_LinkShip_trace_v2 },
             { .type = SYMBOL_FIND_EXPORT, .name = "_ZN11ShipManager13GetDroneCountEv" },
             { 0 } }
};
FuncInfo FUNCINFO(ShipManager_GetDroneCount) = { .nargs   = 1,
                                                 .stdcall = true,
                                                 .args    = { { 4, ARG_PTR, REG_ECX, false } } };

INITWRAP(ShipManager_ModifyDroneCount);
Symbol SYM(ShipManager_ModifyDroneCount) = {
    SYMNAME("ShipManager::ModifyDroneCount"),
    .find = { { .type = SYMBOL_FIND_DISASM, .disasm = &CommandGui_RunCommand_DRONES_trace },
             { .type = SYMBOL_FIND_EXPORT, .name = "_ZN11ShipManager16ModifyDroneCountEi" },
             { 0 } }
};
FuncInfo FUNCINFO(ShipManager_ModifyDroneCount) = {
    .nargs   = 2,
    .stdcall = true,
    .args    = { { 4, ARG_PTR, REG_ECX, false }, { 4, ARG_INT, 0, true } },
    .rettype = RET_VOID
};

INITWRAP(ShipManager_GetMissileCount);
Symbol SYM(ShipManager_GetMissileCount) = {
    SYMNAME("ShipManager::GetMissileCount"),
    .find = { { .type = SYMBOL_FIND_DISASM, .disasm = &ShipStatus_LinkShip_trace_v1 },
             { .type = SYMBOL_FIND_DISASM, .disasm = &ShipStatus_LinkShip_trace_v2 },
             { .type = SYMBOL_FIND_EXPORT, .name = "_ZN11ShipManager15GetMissileCountEv" },
             { 0 } }
};
FuncInfo FUNCINFO(ShipManager_GetMissileCount) = { .nargs   = 1,
                                                   .stdcall = true,
                                                   .args    = { { 4, ARG_PTR, REG_ECX, false } } };

INITWRAP(ShipManager_ModifyScrapCount);
Symbol SYM(ShipManager_ModifyScrapCount) = {
    SYMNAME("ShipManager::ModifyScrapCount"),
    .find = { { .type = SYMBOL_FIND_DISASM, .disasm = &WorldManager_ModifyResources_trace },
             { .type = SYMBOL_FIND_EXPORT, .name = "_ZN11ShipManager16ModifyScrapCountEib" },
             { 0 } }
};
FuncInfo FUNCINFO(ShipManager_ModifyScrapCount) = {
    .nargs   = 3,
    .stdcall = true,
    .args    = { { 4, ARG_PTR, REG_ECX, false }, { 4, ARG_INT, 0, true }, { 4, ARG_INT, 0, true } },
    .rettype = RET_VOID
};

DisasmTrace ShipManager_DamageSystem_trace = {
    .c    = DTRACE_STRREFS,
    .cstr = "ION_ARMOR",
    .mod  = DTRACE_MOD_FUNCSTART,
    .ops  = { { I_PUSH, .outip = DT_OUT_SYM1 },
             { DT_OP(SKIP), .imin = 7, .imax = 15 },
             // just the minimum necessary to
              // disambiguate this from
              // ShipMnaager::PulsarDamage
              { I_MOV, .argf = { 0, ARG_ADDR }, .args = { { 0 }, { .addr = 0 } } },
             { I_MOV, .argf = { 0, ARG_ADDR }, .args = { { 0 }, { .addr = 0x4 } } },
             { I_MOV, .argf = { 0, ARG_ADDR }, .args = { { 0 }, { .addr = 0x18 } } },
             { DT_OP(FINISH) } },
    .out  = { &SYM(ShipManager_DamageSystem) },
};

Symbol SYM(ShipManager_DamageSystem) = {
    SYMNAME("ShipManager::DamageSystem"),
    .find = { { .type = SYMBOL_FIND_DISASM, .disasm = &ShipManager_DamageSystem_trace },
             { .type = SYMBOL_FIND_EXPORT, .name = "_ZN11ShipManager12DamageSystemEi6Damage" },
             { 0 } }
};
FuncInfo FUNCINFO(ShipManager_DamageSystem) = {
    .nargs   = 3,
    .stdcall = true,
    .args    = { { 4, ARG_PTR, REG_ECX, false }, { 4, ARG_INT, 0, true }, { 52, ARG_STRUCT, 0, true } },
    .rettype = RET_VOID
};

DisasmTrace ShipManager_CheckCrystalAugment_trace = {
    .c    = DTRACE_STRREFS,
    .cstr = "CRYSTAL_SHARDS",
    .mod  = DTRACE_MOD_FUNCSTART,
    .ops  = { { I_PUSH, .outip = DT_OUT_SYM1 },
             { DT_OP(SKIP), .imin = 9, .imax = 20 },
             { I_MOV, .argstr = { 0, "CRYSTAL_SHARDS" } },
             { DT_OP(SKIP), .imin = 1, .imax = 4 },
             { I_CALL },   // CALL std::string::string
              { DT_OP(FINISH) } },
    .out  = { &SYM(ShipManager_CheckCrystalAugment) }
};

Symbol SYM(ShipManager_CheckCrystalAugment) = {
    SYMNAME("ShipManager::CheckCrystalAugment"),
    .find = { { .type = SYMBOL_FIND_DISASM, .disasm = &ShipManager_CheckCrystalAugment_trace },
             { .type = SYMBOL_FIND_EXPORT, .name = "_ZN11ShipManager19CheckCrystalAugmentE6Pointf" },
             { 0 } }
};
FuncInfo FUNCINFO(ShipManager_CheckCrystalAugment) = {
    .nargs   = 2,
    .stdcall = true,
    .args    = { { 4, ARG_PTR, REG_ECX, false }, { 8, ARG_STRUCT, 0, true } },
    .rettype = RET_VOID
};

// Goes through all systems, and damages those in the room
DisasmTrace ShipManager_DamageSystem_systems_trace = {
    .c    = DTRACE_ADDR,
    .csym = &SYM(ShipManager_DamageSystem),
    .ops  = { { DT_OP(SKIP), .imin = 15, .imax = 120 },
             { I_TEST },   // damage.iDamage < 0 ? 0 : damage.iDamage
              { I_MOV, .argf = { 0, ARG_ADDR }, .args = { { 0 }, { .addr = 0 } } },
             { I_MOV, .argout = { 0, DT_OUT_SYM1 } },   // this->vSystemList
              { I_CMOVNS },
             { DT_OP(SKIP), .imin = 8, .imax = 30 },
             { I_LEA },
             { I_MOV },                                       // system->vptr
              { I_MOV },                                       // vptr->GetRoomId
              { I_CMP, .argout = { 0, DT_OUT_SYM2 } },         // is it Repairable::GetRoomId, inlined here
              { DT_OP(FINISH) } },
    .out  = { &SYM(ShipManager_vSystemList_offset),            // DT_OUT_SYM1
              &SYM(Repairable_GetRoomId) }
};

Symbol SYM(ShipManager_vSystemList_offset) = {
    SYMNAME("ShipManager->vSystemList"),
    .find = { { .type = SYMBOL_FIND_DISASM, .disasm = &ShipManager_DamageSystem_systems_trace },
             { 0 } }
};

// After armor, the crew in the room are the first to be hurt
DisasmTrace ShipManager_DamageArea_crew_trace = {
    .c    = DTRACE_ADDR,
    .csym = &SYM(ShipManager_DamageArea),
    .ops  = { { DT_OP(SKIP), .imin = 90, .imax = 180 },
             { I_CALL, .argout = { DT_OUT_SYM1 } },   // CALL ShipManager::DamageCrew
              { DT_OP(SKIP), .imin = 1, .imax = 2 },
             { I_SUB,
                .argf = { ARG_REG, ARG_ADDR },
                .args = { { REG_ESP }, { .addr = 0x38 } } },   // it took a crew member and a Damage
              { DT_OP(FINISH) } },
    .out  = { &SYM(ShipManager_DamageCrew) }
};

Symbol SYM(ShipManager_DamageCrew) = {
    SYMNAME("ShipManager::DamageCrew"),
    .find = { { .type = SYMBOL_FIND_DISASM, .disasm = &ShipManager_DamageArea_crew_trace },
             { .type = SYMBOL_FIND_EXPORT,
                .name = "_ZN11ShipManager10DamageCrewEP10CrewMember6Damage" },
             { 0 } }
};
FuncInfo FUNCINFO(ShipManager_DamageCrew) = {
    .nargs   = 3,
    .stdcall = true,
    .args    = { { 4, ARG_PTR, REG_ECX, false }, { 4, ARG_PTR, 0, true }, { 52, ARG_STRUCT, 0, true } },
    .rettype = RET_INT
};

DisasmTrace ShipManager_SunDamage_trace = {
    .c    = DTRACE_CALLS,
    .csym = &SYM(ShipManager_DamageSystem),
    .mod  = DTRACE_MOD_FUNCSTART,
    .ops  = { { I_PUSH, .outip = DT_OUT_SYM1 },
             { DT_OP(SKIP), .imin = 149, .imax = 199 },
             { I_MOV,
                .argf = { ARG_REG, ARG_ADDR },
                .args = { { REG_EBP }, { .addr = 0xffffffff } } },   // damage.ownerId = -1
              { I_MOV,
                .argf = { ARG_REG, ARG_ADDR },
                .args = { { REG_EBP }, { .addr = 0xffffffff } } },   // damage.selfId = -1
              { DT_OP(SKIP), .imin = 8, .imax = 18 },
             { I_CALL, .argf = { ARG_ADDR }, .argsym = &SYM(ShipManager_DamageSystem) },
             { DT_OP(SKIP), .imin = 0, .imax = 4 },
             { I_MOV,
                .argf = { ARG_REG, ARG_ADDR },
                .args = { { REG_ESP }, { .addr = 0x3f800000 } } },   // 1.0 damage
              { DT_OP(SKIP), .imin = 0, .imax = 3 },
             { I_CALL, .argout = { DT_OUT_SYM2 } },                 // CALL
                                                                     // Ship::ProjectileStrike
              { DT_OP(FINISH) } },
    .out  = { &SYM(ShipManager_SunDamage),                           // DT_OUT_SYM1
              &SYM(Ship_ProjectileStrike) }
};

Symbol SYM(ShipManager_SunDamage) = {
    SYMNAME("ShipManager::SunDamage"),
    .find = { { .type = SYMBOL_FIND_DISASM, .disasm = &ShipManager_SunDamage_trace },
             { .type = SYMBOL_FIND_EXPORT, .name = "_ZN11ShipManager9SunDamageEv" },
             { 0 } }
};
FuncInfo FUNCINFO(ShipManager_SunDamage) = {
    .nargs   = 1,
    .stdcall = true,
    .args    = { { 4, ARG_PTR, REG_ECX, false } },
    .rettype = RET_VOID
};

Symbol SYM(ShipManager_Wait) = {
    SYMNAME("ShipManager::Wait"),
    .find = { { .type = SYMBOL_FIND_DISASM, .disasm = &CommandGui_OnLoop_trace },
             { .type = SYMBOL_FIND_EXPORT, .name = "_ZN11ShipManager4WaitEv" },
             { 0 } }
};
FuncInfo FUNCINFO(ShipManager_Wait) = { .nargs   = 1,
                                        .stdcall = true,
                                        .args    = { { 4, ARG_PTR, REG_ECX, false } },
                                        .rettype = RET_VOID };

DisasmTrace ShipManager_JumpLeave_trace = {
    .c    = DTRACE_STRREFS,
    .cstr = "jumpLeave",
    .mod  = DTRACE_MOD_FUNCSTART,
    .ops  = { { I_PUSH, .outip = DT_OUT_SYM1 },
             { DT_OP(SKIP), .imin = 7, .imax = 14 },
             { I_SUB,
                .argf   = { ARG_REG, ARG_ADDR },
                .args   = { { REG_ECX }, { .addr = 1 } },
                .argout = { DT_OUT_SYM2 } },   // this->fuel_count
                                               // -=
                                               // 1
              { DT_OP(FINISH) } },
    .out  = { &SYM(ShipManager_JumpLeave),     // DT_OUT_SYM1
              &SYM(ShipManager_fuel_count_offset) }
};

Symbol SYM(ShipManager_JumpLeave) = {
    SYMNAME("ShipManager::JumpLeave"),
    .find = { { .type = SYMBOL_FIND_DISASM, .disasm = &ShipManager_JumpLeave_trace },
             { .type = SYMBOL_FIND_EXPORT, .name = "_ZN11ShipManager9JumpLeaveEv" },
             { 0 } }
};
FuncInfo FUNCINFO(ShipManager_JumpLeave) = {
    .nargs   = 1,
    .stdcall = true,
    .args    = { { 4, ARG_PTR, REG_ECX, false } },
    .rettype = RET_VOID
};

Symbol SYM(ShipManager_JumpArrive) = {
    SYMNAME("ShipManager::JumpArrive"),
    .find = { { .type = SYMBOL_FIND_DISASM, .disasm = &CommandGui_ForceJumpComplete_trace },
             { .type = SYMBOL_FIND_EXPORT, .name = "_ZN11ShipManager10JumpArriveEv" },
             { 0 } }
};
FuncInfo FUNCINFO(ShipManager_JumpArrive) = {
    .nargs   = 1,
    .stdcall = true,
    .args    = { { 4, ARG_PTR, REG_ECX, false } },
    .rettype = RET_VOID
};

Symbol SYM(ShipManager_fuel_count_offset) = {
    SYMNAME("ShipManager->fuel_count"),
    .find = { { .type = SYMBOL_FIND_DISASM, .disasm = &ShipManager_JumpLeave_trace }, { 0 } }
};

DisasmTrace ShipManager_DamageArea_trace = {
    .c    = DTRACE_STRREFS,
    .cstr = "ACH_CRYSTAL_SHARD",
    .mod  = DTRACE_MOD_FUNCSTART,
    .ops  = { { I_PUSH, .outip = { DT_OUT_SYM1 } },
             { DT_OP(SKIP), .imin = 4, .imax = 14 },
             { I_ADD,
                .argf   = { ARG_REG, ARG_ADDR },
                .args   = { { REG_ECX } },
                .argsym = { 0, &SYM(ShipManager_ship_offset) } },
             { DT_OP(FINISH) } },
    .out  = { &SYM(ShipManager_DamageArea) }
};

// alternate form found in some versions
DisasmTrace ShipManager_DamageArea_trace_2 = {
    .c    = DTRACE_STRREFS,
    .cstr = "ACH_CRYSTAL_SHARD",
    .mod  = DTRACE_MOD_FUNCSTART,
    .ops  = { { I_PUSH, .outip = { DT_OUT_SYM1 } },
             { DT_OP(SKIP), .imin = 28, .imax = 38 },
             { I_LEA, .argf = { 0, ARG_ADDR }, .argsym = { 0, &SYM(ShipManager_ship_offset) } },
             { DT_OP(FINISH) } },
    .out  = { &SYM(ShipManager_DamageArea) }
};

Symbol SYM(ShipManager_DamageArea) = {
    SYMNAME("ShipManager::DamageArea"),
    .find = { { .type = SYMBOL_FIND_DISASM, .disasm = &ShipManager_DamageArea_trace },
             { .type = SYMBOL_FIND_DISASM, .disasm = &ShipManager_DamageArea_trace_2 },
             { .type = SYMBOL_FIND_EXPORT,
                .name = "_ZN11ShipManager10DamageAreaE6Pointf6Damageb" },
             { 0 } }
};
FuncInfo FUNCINFO(ShipManager_DamageArea) = {
    .nargs   = 4,
    .stdcall = true,
    .args    = { { 4, ARG_PTR, REG_ECX, false },
                { 8, ARG_STRUCT, 0, true },
                { 52, ARG_STRUCT, 0, true },
                { 4, ARG_INT, 0, true } },
    .rettype = RET_INT
};

DisasmTrace ShipManager_DamageBeam_trace = {
    .c    = DTRACE_STRREFS,
    .cstr = "ACH_SLUG_BIO",
    .mod  = DTRACE_MOD_FUNCSTART,
    .ops  = { { I_PUSH, .outip = { DT_OUT_SYM1 } },
             { DT_OP(SKIP), .imin = 4, .imax = 14 },
             { I_SUB, .argf = { ARG_REG }, .args = { { REG_ESP } } },
             { DT_OP(FINISH) } },
    .out  = { &SYM(ShipManager_DamageBeam) }
};

Symbol SYM(ShipManager_DamageBeam) = {
    SYMNAME("ShipManager::DamageBeam"),
    .find = { { .type = SYMBOL_FIND_DISASM, .disasm = &ShipManager_DamageBeam_trace },
             { .type = SYMBOL_FIND_EXPORT,
                .name = "_ZN11ShipManager10DamageBeamE6PointfS0_6Damage" },
             { 0 } }
};
FuncInfo FUNCINFO(ShipManager_DamageBeam) = {
    .nargs   = 4,
    .stdcall = true,
    .args    = { { 4, ARG_PTR, REG_ECX, false },
                { 8, ARG_STRUCT, 0, true },
                { 8, ARG_STRUCT, 0, true },
                { 52, ARG_STRUCT, 0, true } },
    .rettype = RET_INT
};

DisasmTrace ShipManager_OnLoop_trace = {
    .c    = DTRACE_STRREFS,
    .cstr = "ACH_TOUGH_SHIP",
    .mod  = DTRACE_MOD_FUNCSTART,
    .ops  = { { I_PUSH, .outip = DT_OUT_SYM1 },
             { DT_OP(SKIP), .imin = 6, .imax = 12 },
             { I_MOV,
                .argf   = { 0, ARG_REG },
                .args   = { { 0 }, { REG_ECX } },
                .argcap = { DT_CAPTURE1 } },   // this
                                               // pointer
              { DT_OP(SKIP), .imin = 1, .imax = 6 },
             { I_MOV,
                .argf   = { ARG_REG, ARG_ADDR },
                .args   = { { REG_ESP } },
                .argstr = { 0, "reactor" } },
             { DT_OP(SKIP), .imin = 75, .imax = 175 },
             { I_MOV,
                .argf   = { ARG_REG },
                .args   = { { REG_ECX } },
                .argout = { 0, DT_OUT_SYM2 } },   // this->hackingSystem
              { DT_OP(SKIP), .imin = 0, .imax = 2 },
             { I_CALL,
                .argf   = { ARG_PTRSIZE },
                .args   = { { .ptrsize = -2 } },
                .argout = { DT_OUT_SYM3 } },   // CALL HackingSystem::GetSpendDrone
              { DT_OP(SKIP), .imin = 1, .imax = 4, .flow = DT_FLOW_JMP_BOTH },
             { I_MOV, .argf = { ARG_REG, ARG_ADDR }, .args = { { REG_ESP }, { .addr = -1 } } },
             { DT_OP(SKIP), .imin = 0, .imax = 3 },
             { I_CALL, .argf = { ARG_ADDR }, .argsym = { &SYM(ShipManager_ModifyDroneCount) } },
             { DT_OP(SKIP), .imin = 5, .imax = 11, .flow = DT_FLOW_JMP_BOTH },
             { I_CMOVLE },
             { DT_OP(SKIP), .imin = 125, .imax = 475 },
             { I_CALL, .argout = { DT_OUT_SYM4 } },   // CALL
                                                       // ShipSystem::GetExploded
              { I_TEST, .argf = { ARG_REG, ARG_REG }, .args = { { REG_AL }, { REG_AL } } },
             { DT_OP(SKIP), .imin = 1, .imax = 6, .flow = DT_FLOW_JMP_BOTH },
             { I_CALL, .argf = { ARG_ADDR }, .argsym = { &SYM(ShipManager_DamageHull) } },
             { DT_OP(FINISH) } },
    .out  = { &SYM(ShipManager_OnLoop),                 // DT_OUT_SYM1
              &SYM(ShipManager_hackingSystem_offset),   // DT_OUT_SYM2
              &SYM(HackingSystem_GetSpendDrone),        // DT_OUT_SYM3
              &SYM(ShipSystem_GetExploded) }
};

Symbol SYM(ShipManager_OnLoop) = {
    SYMNAME("ShipManager::OnLoop"),
    .find = { { .type = SYMBOL_FIND_DISASM, .disasm = &ShipManager_OnLoop_trace }, { 0 } }
};
FuncInfo FUNCINFO(ShipManager_OnLoop) = { .nargs   = 1,
                                          .stdcall = true,
                                          .args    = { { 4, ARG_PTR, REG_ECX, false } },
                                          .rettype = RET_VOID };

INITWRAP(ShipManager_HasSystem);
Symbol SYM(ShipManager_HasSystem) = {
    SYMNAME("ShipManager::HasSystem"),
    .find = { { .type = SYMBOL_FIND_DISASM, .disasm = &Equipment_AddWeapon_trace },
             { .type = SYMBOL_FIND_EXPORT, .name = "_ZN11ShipManager9HasSystemEi" },
             { 0 } }
};
FuncInfo FUNCINFO(ShipManager_HasSystem) = {
    .nargs   = 2,
    .stdcall = true,
    .args    = { { 4, ARG_PTR, REG_ECX, false }, { 4, ARG_INT, 0, true } },
    .rettype = RET_INT
};

Symbol SYM(ShipManager_GetWeaponTotal) = {
    SYMNAME("ShipManager::GetWeaponTotal"),
    .find = { { .type = SYMBOL_FIND_DISASM, .disasm = &Equipment_AddWeapon_trace },
             { .type = SYMBOL_FIND_EXPORT, .name = "_ZN11ShipManager14GetWeaponTotalEv" },
             { 0 } }
};
FuncInfo FUNCINFO(ShipManager_GetWeaponTotal) = {
    .nargs   = 1,
    .stdcall = true,
    .args    = { { 4, ARG_PTR, REG_ECX, false } },
    .rettype = RET_INT
};

Symbol SYM(ShipManager_AddWeapon) = {
    SYMNAME("ShipManager::AddWeapon"),
    .find = { { .type = SYMBOL_FIND_DISASM, .disasm = &Equipment_AddWeapon_trace },
             { .type = SYMBOL_FIND_EXPORT,
                .name = "_ZN11ShipManager9AddWeaponEPK15WeaponBlueprinti" },
             { 0 } }
};
FuncInfo FUNCINFO(ShipManager_AddWeapon) = {
    .nargs   = 3,
    .stdcall = true,
    .args    = { { 4, ARG_PTR, REG_ECX, false }, { 4, ARG_PTR, 0, true }, { 4, ARG_INT, 0, true } },
    .rettype = RET_INT
};

DisasmTrace ShipManager_PowerWeapon_trace = {
    .c    = DTRACE_STRREFS,
    .cstr = "Shouldn't be powering weapons, no weapon system\n",
    .mod  = DTRACE_MOD_FUNCSTART,
    .ops  = { { I_PUSH, .outip = DT_OUT_SYM1 },
             { DT_OP(SKIP), .imin = 10, .imax = 20, .flow = DT_FLOW_JMP_BOTH },
             { I_MOV,
                .argf   = { ARG_REG, ARG_REG },
                .args   = { { REG_ECX }, { REG_ECX } },
                .argout = { 0, DT_OUT_SYM2 } },        // this->weaponSystem
              { DT_OP(SKIP), .imin = 3, .imax = 9 },
             { I_CALL, .argout = { DT_OUT_SYM3 } },   // CALL
                                                       // WeaponSystem::PowerWeapon
              { DT_OP(SKIP), .imin = 5, .imax = 13 },
             { I_RETN, .argf = { ARG_ADDR }, .args = { { .addr = 0x0c } } },   // 3
                                                                                // stack
                                                                                // params
              { DT_OP(FINISH) } },
    .out  = { &SYM(ShipManager_PowerWeapon),                                    // DT_OUT_SYM1
              &SYM(ShipManager_weaponSystem_offset),                            // DT_OUT_SYM2
              &SYM(WeaponSystem_PowerWeapon) }
};

Symbol SYM(ShipManager_PowerWeapon) = {
    SYMNAME("ShipManager::PowerWeapon"),
    .find = { { .type = SYMBOL_FIND_DISASM, .disasm = &ShipManager_PowerWeapon_trace },
             { .type = SYMBOL_FIND_EXPORT,
                .name = "_ZN11ShipManager11PowerWeaponEP17ProjectileFactorybb" },
             { 0 } }
};
FuncInfo FUNCINFO(ShipManager_PowerWeapon) = {
    .nargs   = 4,
    .stdcall = true,
    .args    = { { 4, ARG_PTR, REG_ECX, false },
                { 4, ARG_PTR, 0, true },
                { 4, ARG_INT, 0, true },
                { 4, ARG_INT, 0, true } },
    .rettype = RET_INT
};

DisasmTrace ShipManager_DePowerWeapon_trace = {
    .c    = DTRACE_STRREFS,
    .cstr = "Shouldn't be powering weapons, no weapon system\n",
    .mod  = DTRACE_MOD_FUNCSTART,
    .ops  = { { I_PUSH, .outip = DT_OUT_SYM1 },
             { DT_OP(SKIP), .imin = 18, .imax = 30 },
             { I_RETN, .argf = { ARG_ADDR }, .args = { { .addr = 0x8 } } },   // 2
                                                                               // stack
                                                                               // params
              { DT_OP(FINISH) } },
    .out  = { &SYM(ShipManager_DePowerWeapon) }
};

Symbol SYM(ShipManager_DePowerWeapon) = {
    SYMNAME("ShipManager::DePowerWeapon"),
    .find = { { .type = SYMBOL_FIND_DISASM, .disasm = &ShipManager_DePowerWeapon_trace },
             { .type = SYMBOL_FIND_EXPORT,
                .name = "_ZN11ShipManager13DePowerWeaponEP17ProjectileFactoryb" },
             { 0 } }
};
FuncInfo FUNCINFO(ShipManager_DePowerWeapon) = {
    .nargs   = 3,
    .stdcall = true,
    .args    = { { 4, ARG_PTR, REG_ECX, false }, { 4, ARG_PTR, 0, true }, { 4, ARG_INT, 0, true } },
    .rettype = RET_INT
};

Symbol SYM(ShipManager_weaponSystem_offset) = {
    SYMNAME("ShipManager->weaponSystem"),
    .find = { { .type = SYMBOL_FIND_DISASM, .disasm = &ShipManager_PowerWeapon_trace }, { 0 } }
};

DisasmTrace ShipManager_GetWeaponTotal_trace = {
    .c    = DTRACE_ADDR,
    .csym = &SYM(ShipManager_GetWeaponTotal),
    .ops  = { { DT_OP(SKIP), .imin = 4, .imax = 12 },
             { I_SUB,
                .argf   = { 0, ARG_PTRSIZE },
                .args   = { { 0 }, { .ptrsize = 4 } },
                .argout = { 0, DT_OUT_SYM1 },
                .argcap = { DT_CAPTURE1 } },   // weaponSystem->weapons
              { I_SAR, .argf = { ARG_MATCH }, .argcap = { DT_MATCH1 } },
             { DT_OP(FINISH) } },
    .out  = { &SYM(WeaponSystem_weapons_offset) }
};

Symbol SYM(ShipManager_AddDrone) = {
    SYMNAME("ShipManager::AddDrone"),
    .find = { { .type = SYMBOL_FIND_DISASM, .disasm = &Equipment_AddDrone_trace },
             { .type = SYMBOL_FIND_EXPORT,
                .name = "_ZN11ShipManager8AddDroneEPK14DroneBlueprinti" },
             { 0 } }
};
FuncInfo FUNCINFO(ShipManager_AddDrone) = {
    .nargs   = 3,
    .stdcall = true,
    .args    = { { 4, ARG_PTR, REG_ECX, false }, { 4, ARG_PTR, 0, true }, { 4, ARG_INT, 0, true } },
    .rettype = RET_PTR
};

DisasmTrace ShipManager_AddDrone_trace = {
    .c    = DTRACE_ADDR,
    .csym = &SYM(ShipManager_AddDrone),
    .ops  = { { DT_OP(SKIP), .imin = 13, .imax = 21, .flow = DT_FLOW_JMP_BOTH },
             { I_MOV,
                .argf   = { 0, ARG_REG },
                .args   = { { 0 }, { REG_ECX } },
                .argcap = { DT_CAPTURE1 } },   // capture
                                               // this
                                               // pointer
              { DT_OP(SKIP), .imin = 0, .imax = 6, .flow = DT_FLOW_JMP_BOTH },
             { I_CALL },                      // CALL
                                               // ShipManager::CreateCrewDrone
              { DT_OP(SKIP), .imin = 3, .imax = 9, .flow = DT_FLOW_JMP_BOTH },
             { I_CALL },                      // CALL
                                               // ShipManager::CreateSpaceDrone
              { DT_OP(SKIP), .imin = 2, .imax = 8, .flow = DT_FLOW_JMP_BOTH },
             { I_MOV,
                .argf   = { ARG_REG, ARG_REG },
                .args   = { { REG_ECX } },
                .argcap = { 0, DT_MATCH1 },
                .argout = { 0, DT_OUT_SYM1 } },        // this->droneSystem
              { DT_OP(SKIP), .imin = 0, .imax = 4 },
             { I_CALL, .argout = { DT_OUT_SYM2 } },   // CALL
                                                       // DroneSystem::AddDrone
              { DT_OP(FINISH) } },
    .out  = { &SYM(ShipManager_droneSystem_offset),    // DT_OUT_SYM1
              &SYM(DroneSystem_AddDrone) }
};

Symbol SYM(ShipManager_droneSystem_offset) = {
    SYMNAME("ShipManager->droneSystem"),
    .find = { { .type = SYMBOL_FIND_DISASM, .disasm = &ShipManager_AddDrone_trace }, { 0 } }
};

Symbol SYM(ShipManager_GetDroneTotal) = {
    SYMNAME("ShipManager::GetDroneTotal"),
    .find = { { .type = SYMBOL_FIND_DISASM, .disasm = &Equipment_AddDrone_trace },
             { .type = SYMBOL_FIND_EXPORT, .name = "_ZN11ShipManager13GetDroneTotalEv" },
             { 0 } }
};

DisasmTrace ShipManager_GetDroneTotal_trace = {
    .c    = DTRACE_ADDR,
    .csym = &SYM(ShipManager_GetDroneTotal),
    .ops  = { { DT_OP(SKIP), .imin = 4, .imax = 12 },
             { I_SUB,
                .argf   = { 0, ARG_PTRSIZE },
                .args   = { { 0 }, { .ptrsize = 4 } },
                .argout = { 0, DT_OUT_SYM1 },
                .argcap = { DT_CAPTURE1 } },   // droneSystem->drones
              { I_SAR, .argf = { ARG_MATCH }, .argcap = { DT_MATCH1 } },
             { DT_OP(FINISH) } },
    .out  = { &SYM(DroneSystem_drones_offset) }
};

DisasmTrace ShipManager_ModifyDroneCount_trace = {
    .c    = DTRACE_ADDR,
    .csym = &SYM(ShipManager_ModifyDroneCount),
    .ops  = { { DT_OP(SKIP), .imin = 9, .imax = 15, .flow = DT_FLOW_JMP_BOTH },
             { I_MOV,
                .argf   = { ARG_REG, ARG_ADDR },
                .args   = { { REG_ECX } },
                .argsym = { 0, &SYM(ShipManager_droneSystem_offset) } },   // this->droneSystem
              { DT_OP(SKIP), .imin = 0, .imax = 4 },
             { I_CALL, .argout = { DT_OUT_SYM1 } },                       // CALL
                                                       // DroneSystem::ModifyDroneCount
              { DT_OP(FINISH) } },
    .out  = { &SYM(DroneSystem_ModifyDroneCount) }
};

DisasmTrace ShipManager_AddItem_trace = {
    .c    = DTRACE_CALLS,
    .csym = &SYM(DroneSystem_ModifyDroneCount),
    .mod  = DTRACE_MOD_FUNCSTART,
    .ops  = { { I_PUSH, .outip = DT_OUT_SYM1 },
             { DT_OP(SKIP), .imin = 7, .imax = 16 },
             { I_CMP, .argf = { 0, ARG_ADDR }, .args = { { 0 }, { .addr = 1 } } },
             { DT_OP(SKIP), .imin = 1, .imax = 4 },
             { I_CMP, .argf = { 0, ARG_ADDR }, .args = { { 0 }, { .addr = 2 } } },
             { DT_OP(FINISH) } },
    .out  = { &SYM(ShipManager_AddItem) }
};

Symbol SYM(ShipManager_AddItem) = {
    SYMNAME("ShipManager::AddItem"),
    .find = { { .type = SYMBOL_FIND_DISASM, .disasm = &ShipManager_AddItem_trace },
             { .type = SYMBOL_FIND_EXPORT, .name = "_ZN11ShipManager7AddItemEPK13ItemBlueprint" },
             { 0 } }
};

FuncInfo FUNCINFO(ShipManager_AddItem) = {
    .nargs   = 2,
    .stdcall = true,
    .args    = { { 4, ARG_PTR, REG_ECX, false }, { 4, ARG_PTR, 0, true } },
    .rettype = RET_VOID
};

DisasmTrace ShipManager_PowerDrone_trace = {
    .c    = DTRACE_STRREFS,
    .cstr = "Shouldn't be powering drones, no drone system\n",
    .mod  = DTRACE_MOD_FUNCSTART,
    .ops  = { { I_PUSH, .outip = DT_OUT_SYM1 },
             { DT_OP(SKIP), .imin = 11, .imax = 19 },
             { I_CMP, .argf = { 0, ARG_ADDR }, .args = { { 0 }, { .addr = -1 } } },
             { DT_OP(SKIP), .imin = 7, .imax = 15 },
             { I_MOV,
                .argf   = { ARG_REG, ARG_ADDR },
                .args   = { { REG_ECX } },
                .argsym = { 0, &SYM(ShipManager_droneSystem_offset) } },   // this->droneSystem
              { DT_OP(SKIP), .imin = 3, .imax = 9, .flow = DT_FLOW_JMP_BOTH },
             { I_CALL, .argout = { DT_OUT_SYM2 } },   // CALL DroneSystem::PowerDrone
              { DT_OP(SKIP), .imin = 5, .imax = 13 },
             { I_RETN, .argf = { ARG_ADDR }, .args = { { .addr = 0x10 } } },   // 3
                                                                                // stack
                                                                                // params
              { DT_OP(FINISH) } },
    .out  = { &SYM(ShipManager_PowerDrone),                                     // DT_OUT_SYM1
              &SYM(DroneSystem_PowerDrone) }
};

Symbol SYM(ShipManager_PowerDrone) = {
    SYMNAME("ShipManager::PowerDrone"),
    .find = { { .type = SYMBOL_FIND_DISASM, .disasm = &ShipManager_PowerDrone_trace },
             { .type = SYMBOL_FIND_EXPORT, .name = "_ZN11ShipManager10PowerDroneEP5Droneibb" },
             { 0 } }
};
FuncInfo FUNCINFO(ShipManager_PowerDrone) = {
    .nargs   = 5,
    .stdcall = true,
    .args    = { { 4, ARG_PTR, REG_ECX, false },
                { 4, ARG_PTR, 0, true },
                { 4, ARG_INT, 0, true },
                { 4, ARG_INT, 0, true },
                { 4, ARG_INT, 0, true } },
    .rettype = RET_INT
};

DisasmTrace ShipManager_DePowerDrone_trace = {
    .c    = DTRACE_STRREFS,
    .cstr = "Shouldn't be powering drones, no drone system\n",
    .mod  = DTRACE_MOD_FUNCSTART,
    .ops  = { { I_PUSH, .outip = DT_OUT_SYM1 },
             { DT_OP(SKIP), .imin = 9, .imax = 17, .flow = DT_FLOW_JMP_BOTH },
             { I_MOV,
                .argf   = { ARG_REG, ARG_ADDR },
                .args   = { { REG_ECX } },
                .argsym = { 0, &SYM(ShipManager_droneSystem_offset) } },   // this->droneSystem
              { DT_OP(SKIP), .imin = 2, .imax = 7 },
             { I_CALL, .argout = { DT_OUT_SYM2 } },   // CALL DroneSystem::DePowerDrone
              { DT_OP(SKIP), .imin = 5, .imax = 13 },
             { I_RETN, .argf = { ARG_ADDR }, .args = { { .addr = 0x8 } } },   // 2
                                                                               // stack
                                                                               // params
              { DT_OP(FINISH) } },
    .out  = { &SYM(ShipManager_DePowerDrone),                                  // DT_OUT_SYM1
              &SYM(DroneSystem_DePowerDrone) }
};

Symbol SYM(ShipManager_DePowerDrone) = {
    SYMNAME("ShipManager::DePowerDrone"),
    .find = { { .type = SYMBOL_FIND_DISASM, .disasm = &ShipManager_DePowerDrone_trace },
             { .type = SYMBOL_FIND_EXPORT, .name = "_ZN11ShipManager12DePowerDroneEP5Droneb" },
             { 0 } }
};
FuncInfo FUNCINFO(ShipManager_DePowerDrone) = {
    .nargs   = 3,
    .stdcall = true,
    .args    = { { 4, ARG_PTR, REG_ECX, false }, { 4, ARG_PTR, 0, true }, { 4, ARG_INT, 0, true } },
    .rettype = RET_INT
};

Symbol SYM(ShipManager_hackingSystem_offset) = {
    SYMNAME("ShipManager->hackingSystem"),
    .find = { { .type = SYMBOL_FIND_DISASM, .disasm = &ShipManager_OnLoop_trace }, { 0 } }
};

Symbol SYM(ShipManager_ExportShip) = {
    SYMNAME("ShipManager::ExportShip"),
    .find = { { .type = SYMBOL_FIND_DISASM, .disasm = &WorldManager_SaveGame_ship_trace },
             { .type = SYMBOL_FIND_EXPORT, .name = "_ZN11ShipManager10ExportShipEi" },
             { 0 } }
};

Symbol SYM(ShipManager_ExportBattleState) = {
    SYMNAME("ShipManager::ExportBattleState"),
    .find = { { .type = SYMBOL_FIND_DISASM, .disasm = &WorldManager_SaveGame_ship_trace },
             { .type = SYMBOL_FIND_EXPORT, .name = "_ZN11ShipManager17ExportBattleStateEi" },
             { 0 } }
};

DisasmTrace ShipManager_ExportShip_trace = {
    .c    = DTRACE_ADDR,
    .csym = &SYM(ShipManager_ExportShip),
    .ops  = { { DT_OP(SKIP), .imin = 70, .imax = 130 },   // blueprint and the starting crew's names
              { I_MOVZX,
                .argf   = { 0, ARG_PTRSIZE },
                .args   = { { 0 }, { .ptrsize = 1 } },
                .argcap = { 0, DT_CAPTURE1 },
                .argout = { 0, DT_OUT_SYM1 } },   // this->hostile
              { I_MOV },
             { I_MOV },
             { I_CALL, .argcap = { DT_CAPTURE2 } },   // CALL FileHelper::writeInt
              { I_MOVSS, .argf = { 0, ARG_REG }, .argcap = { 0, DT_MATCH1 } },   // this->jump_timer
              { I_MOV },
             { I_MOVSS },
             { I_CALL, .argcap = { DT_CAPTURE3 } },   // CALL FileHelper::writeFloat
              { I_MOVZX,
                .argf   = { 0, ARG_REG },
                .argcap = { 0, DT_MATCH1 },
                .argout = { 0, DT_OUT_SYM2 } },   // this->bJumping
              { I_MOV },
             { I_MOV },
             { I_CALL, .argf = { ARG_MATCH }, .argcap = { DT_MATCH2 } },   // writeInt
              { I_MOVSS,
                .argf   = { 0, ARG_REG },
                .argcap = { 0, DT_MATCH1 } },   // this->jumpAnimation
              { I_MOV },
             { I_MOVSS },
             { I_CALL, .argf = { ARG_MATCH }, .argcap = { DT_MATCH3 } },   // writeFloat
              { DT_OP(FINISH) } },
    .out  = { &SYM(ShipManager_hostile_offset),                            // DT_OUT_SYM1
              &SYM(ShipManager_bJumping_offset) }
};

Symbol SYM(ShipManager_hostile_offset) = {
    SYMNAME("ShipManager->hostile"),
    .find = { { .type = SYMBOL_FIND_DISASM, .disasm = &ShipManager_ExportShip_trace }, { 0 } }
};

// fireSpreader.UpdateSpread(); then for each room: the air that fires and breaches use up
DisasmTrace ShipManager_UpdateEnvironment_trace = {
    .c    = DTRACE_CALLS,
    .csym = &SYM(CFPS_GetSpeedFactor),
    .mod  = DTRACE_MOD_FUNCSTART,
    .ops  = { { I_PUSH, .outip = DT_OUT_SYM1 },
             { I_LEA,
                .argf   = { 0, ARG_REG },
                .args   = { { 0 }, { REG_ECX } },
                .argout = { 0, DT_OUT_SYM2 } },   // &this->fireSpreader
             { DT_OP(SKIP), .imin = 10, .imax = 14 },
             { I_CALL },   // CALL Spreader<Fire>::UpdateSpread
             { DT_OP(SKIP), .imin = 24, .imax = 40 },
             { I_CALL, .argf = { ARG_ADDR }, .argsym = { &SYM(CFPS_GetSpeedFactor) } },
             { DT_OP(SKIP), .imin = 3, .imax = 5 },
             { I_CALL, .argout = { DT_OUT_SYM3 } },   // CALL Spreader<Fire>::CounterRoom
             { DT_OP(SKIP), .imin = 6, .imax = 10 },
             { I_CALL, .argout = { DT_OUT_SYM4 } },   // CALL Ship::ContainsHullBreach
             { DT_OP(FINISH) } },
    .out  = { &SYM(ShipManager_UpdateEnvironment),
              &SYM(ShipManager_fireSpreader_offset),
              &SYM(FireSpreader_CounterRoom),
              &SYM(Ship_ContainsHullBreach) }
};

Symbol SYM(ShipManager_UpdateEnvironment) = {
    SYMNAME("ShipManager::UpdateEnvironment"),
    .find = { { .type = SYMBOL_FIND_DISASM, .disasm = &ShipManager_UpdateEnvironment_trace }, { 0 } }
};

Symbol SYM(ShipManager_fireSpreader_offset) = {
    SYMNAME("ShipManager->fireSpreader"),
    .find = { { .type = SYMBOL_FIND_DISASM, .disasm = &ShipManager_UpdateEnvironment_trace }, { 0 } }
};

Symbol SYM(FireSpreader_CounterRoom) = {
    SYMNAME("Spreader<Fire>::CounterRoom"),
    .find = { { .type = SYMBOL_FIND_DISASM, .disasm = &ShipManager_UpdateEnvironment_trace }, { 0 } }
};

// At its end it keeps the number in roomCount, a vector<int> that is made longer if necessary
DisasmTrace FireSpreader_CounterRoom_trace = {
    .c    = DTRACE_ADDR,
    .csym = &SYM(FireSpreader_CounterRoom),
    .ops  = { { DT_OP(SKIP), .imin = 85, .imax = 115 },
             { I_MOV, .argcap = { 0, DT_CAPTURE1 }, .argout = { 0, DT_OUT_SYM1 } },   // roomCount.start
             { I_MOV, .argf = { 0, ARG_REG }, .argcap = { 0, DT_MATCH1 } },             // roomCount.finish
             { I_MOV },
             { I_SUB },
             { I_MOV },
             { I_SAR, .argf = { 0, ARG_ADDR }, .args = { { 0 }, { .addr = 2 } } },
             { I_CMP },
             { I_JL },
             { DT_OP(FINISH) } },
    .out  = { &SYM(FireSpreader_roomCount_offset) }
};

// The same, compiled differently
DisasmTrace FireSpreader_CounterRoom_alt_trace = {
    .c    = DTRACE_ADDR,
    .csym = &SYM(FireSpreader_CounterRoom),
    .ops  = { { DT_OP(SKIP), .imin = 85, .imax = 115 },
             { I_MOV, .argcap = { 0, DT_CAPTURE1 } },                         // roomCount.finish
             { I_MOV, .argf = { 0, ARG_REG }, .argcap = { 0, DT_MATCH1 } },   // roomCount.start
             { I_LEA,
                .argf   = { 0, ARG_REG },
                .argcap = { 0, DT_MATCH1 },
                .argout = { 0, DT_OUT_SYM1 } },   // &roomCount
             { DT_OP(SKIP), .imin = 1, .imax = 1 },
             { I_MOV },
             { I_SUB },
             { I_SAR, .argf = { 0, ARG_ADDR }, .args = { { 0 }, { .addr = 2 } } },
             { I_CMP },
             { I_JL },
             { DT_OP(FINISH) } },
    .out  = { &SYM(FireSpreader_roomCount_offset) }
};

Symbol SYM(FireSpreader_roomCount_offset) = {
    SYMNAME("Spreader<Fire>->roomCount"),
    .find = { { .type = SYMBOL_FIND_DISASM, .disasm = &FireSpreader_CounterRoom_trace },
             { .type = SYMBOL_FIND_DISASM, .disasm = &FireSpreader_CounterRoom_alt_trace },
             { 0 } }
};

INITWRAP(ShipManager_GetNetDodgeFactor);
Symbol SYM(ShipManager_GetNetDodgeFactor) = {
    SYMNAME("ShipManager::GetNetDodgeFactor"),
    .find = { { .type = SYMBOL_FIND_DISASM, .disasm = &ShipStatus_RenderEvadeOxygen_evade_trace },
             { .type = SYMBOL_FIND_EXPORT, .name = "_ZN11ShipManager17GetNetDodgeFactorEv" },
             { 0 } }
};
FuncInfo FUNCINFO(ShipManager_GetNetDodgeFactor) = { .nargs   = 1,
                                                     .stdcall = true,
                                                     .args = { { 4, ARG_PTR, REG_ECX, false } } };

DisasmTrace ShipManager_GetNetDodgeFactor_trace = {
    .c    = DTRACE_ADDR,
    .csym = &SYM(ShipManager_GetNetDodgeFactor),
    .ops  = { { DT_OP(SKIP), .imin = 3, .imax = 10 },
             { I_CALL, .argout = { DT_OUT_SYM1 } },   // CALL ShipManager::GetDodgeFactor
              { DT_OP(SKIP), .imin = 4, .imax = 16 },
             { I_LEA, .argf = { 0, ARG_ADDR }, .args = { { 0 }, { .addr = 60 } } },   // + 60 for the cloak
              { DT_OP(FINISH) } },
    .out  = { &SYM(ShipManager_GetDodgeFactor) }
};

INITWRAP(ShipManager_GetDodgeFactor);
Symbol SYM(ShipManager_GetDodgeFactor) = {
    SYMNAME("ShipManager::GetDodgeFactor"),
    .find = { { .type = SYMBOL_FIND_DISASM, .disasm = &ShipManager_GetNetDodgeFactor_trace },
             { .type = SYMBOL_FIND_EXPORT, .name = "_ZN11ShipManager14GetDodgeFactorEv" },
             { 0 } }
};
FuncInfo FUNCINFO(ShipManager_GetDodgeFactor) = { .nargs   = 1,
                                                  .stdcall = true,
                                                  .args    = { { 4, ARG_PTR, REG_ECX, false } } };
