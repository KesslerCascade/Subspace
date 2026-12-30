#include "ftl/crewmember.h"
#include "ftl/worldmanager.h"
#include "hook/disasmtrace.h"
#include "hook/vtable.h"

// if (!IsDead() && crewAnim->status != 3) return true; else return clone_ready;
DisasmTrace CrewMember_CountForVictory_trace = {
    .c    = DTRACE_VTABLE,
    .cstr = "10CrewMember",
    .ops  = { { I_MOV,
                .argf  = { 0, ARG_REG },
                .args  = { { 0 }, { REG_ECX } },
                .outip = DT_OUT_SYM1 },
             { DT_OP(SKIP), .imin = 4, .imax = 8 },
             { I_CMP },   // is it CrewMember::IsDead, which is inlined here
              { I_JNZ },
             { I_MOVZX, .argout = { 0, DT_OUT_SYM2 } },   // this->bDead
              { I_TEST },
             { I_JNZ },
             { I_MOV },                                                 // this->crewAnim
              { I_MOV, .argf = { 0, ARG_ADDR }, .args = { { 0 }, { .addr = 1 } } },   // true
              { I_CMP, .argf = { 0, ARG_ADDR }, .args = { { 0 }, { .addr = 3 } } },   // status == 3
              { DT_OP(JMP), .inst = I_JZ },
             { I_MOVZX, .argout = { 0, DT_OUT_SYM3 } },   // this->clone_ready
              { DT_OP(FINISH) } },
    .out  = { &SYM(CrewMember_CountForVictory),   // DT_OUT_SYM1
              &SYM(CrewMember_bDead_offset),      // DT_OUT_SYM2
              &SYM(CrewMember_clone_ready_offset) }
};

Symbol SYM(CrewMember_CountForVictory) = {
    SYMNAME("CrewMember::CountForVictory"),
    .find = { { .type = SYMBOL_FIND_DISASM, .disasm = &CrewMember_CountForVictory_trace },
             { .type = SYMBOL_FIND_EXPORT, .name = "_ZN10CrewMember15CountForVictoryEv" },
             { 0 } }
};

Symbol SYM(CrewMember_bDead_offset) = {
    SYMNAME("CrewMember->bDead"),
    .find = { { .type = SYMBOL_FIND_DISASM, .disasm = &CrewMember_CountForVictory_trace }, { 0 } }
};

Symbol SYM(CrewMember_clone_ready_offset) = {
    SYMNAME("CrewMember->clone_ready"),
    .find = { { .type = SYMBOL_FIND_DISASM, .disasm = &CrewMember_CountForVictory_trace }, { 0 } }
};

static void CrewMember_vtable_CountForVictory_find(addr_t base, Symbol* sym, SymbolFind* find)
{
    if (!symResolve(base, CrewMember_CountForVictory))
        return;

    sa_uintptr funcs;
    saInit(&funcs, uintptr, 64);
    vtableFunctions(base, "10CrewMember", &funcs);

    int slot = saFind(funcs, uintptr, SYM(CrewMember_CountForVictory).addr);
    if (slot != -1) {
        sym->addr     = slot * sizeof(addr_t);
        sym->resolved = true;
    }

    saDestroy(&funcs);
}

Symbol SYM(CrewMember_vtable_CountForVictory_offset) = {
    SYMNAME("CrewMember->CountForVictory"),
    .find = { { .type = SYMBOL_FIND_CUSTOM, .func = CrewMember_vtable_CountForVictory_find },
             { 0 } }
};

// The only virtual function of the class that returns a string
DisasmTrace CrewMember_GetSpecies_trace = {
    .c    = DTRACE_VTABLE,
    .cstr = "10CrewMember",
    .ops  = { { I_PUSH, .outip = DT_OUT_SYM1 },
             { DT_OP(SKIP), .imin = 8, .imax = 14 },
             { I_MOV },   // this, from the stack
              { I_MOV,
                .argf = { ARG_REG, ARG_REG },
                .args = { { REG_ECX }, { REG_EAX } } },   // the returned string's buffer
              { I_MOV, .argout = { 0, DT_OUT_SYM2 } },     // this->species, its text
              { I_MOV },                                   // and its length
              { I_MOV },
             { I_ADD },
             { I_JZ },
             { DT_OP(FINISH) } },
    .out  = { &SYM(CrewMember_GetSpecies),   // DT_OUT_SYM1
              &SYM(CrewMember_species_offset) }
};

Symbol SYM(CrewMember_GetSpecies) = {
    SYMNAME("CrewMember::GetSpecies"),
    .find = { { .type = SYMBOL_FIND_DISASM, .disasm = &CrewMember_GetSpecies_trace },
             { .type = SYMBOL_FIND_EXPORT, .name = "_ZN10CrewMember10GetSpeciesB5cxx11Ev" },
             { 0 } }
};

Symbol SYM(CrewMember_species_offset) = {
    SYMNAME("CrewMember->species"),
    .find = { { .type = SYMBOL_FIND_DISASM, .disasm = &CrewMember_GetSpecies_trace }, { 0 } }
};

// Factory.OnLoop counts everyone and collects the names of the player's crew
DisasmTrace CrewMemberFactory_OnLoop_trace = {
    .c    = DTRACE_ADDR,
    .csym = &SYM(CrewMemberFactory_OnLoop),
    .ops  = { { DT_OP(SKIP), .imin = 35, .imax = 60, .flow = DT_FLOW_JMP_BOTH },
             { I_CMP,
                .argf   = { ARG_ADDR, ARG_ADDR },
                .args   = { { 0 }, { .addr = 0 } },
                .argsym = { &SYM(CrewMember_clone_ready_offset) } },
             { DT_OP(SKIP), .imin = 8, .imax = 16, .flow = DT_FLOW_JMP_BOTH },
             { I_ADD,
                .argf = { ARG_ADDR, ARG_ADDR },
                .args = { { .addr = 0 }, { .addr = 1 } } },   // this->playerCrew++
              { DT_OP(SKIP), .imin = 1, .imax = 6 },
             { DT_OP(CALL) },
             { I_PUSH, .outip = DT_OUT_SYM1 },   // CrewMember::GetLongName
              { DT_OP(SKIP), .imin = 7, .imax = 13 },
             { I_CMP,
                .argf = { ARG_PTRSIZE, ARG_ADDR },
                .args = { { .ptrsize = 1 }, { .addr = 0 } } },   // this->crewNameLong.isLiteral
              { I_JNZ },
             { I_ADD, .argout = { 0, DT_OUT_SYM2 } },             // &this->crewNameLong
              { DT_OP(SKIP), .imin = 2, .imax = 5 },
             { I_CALL },                                          // CALL TextLibrary::GetText
              { DT_OP(FINISH) } },
    .out  = { &SYM(CrewMember_GetLongName),   // DT_OUT_SYM1
              &SYM(CrewMember_crewNameLong_offset) }
};

Symbol SYM(CrewMember_GetLongName) = {
    SYMNAME("CrewMember::GetLongName"),
    .find = { { .type = SYMBOL_FIND_DISASM, .disasm = &CrewMemberFactory_OnLoop_trace },
             { .type = SYMBOL_FIND_EXPORT, .name = "_ZN10CrewMember11GetLongNameB5cxx11Ev" },
             { 0 } }
};

Symbol SYM(CrewMember_crewNameLong_offset) = {
    SYMNAME("CrewMember->crewNameLong"),
    .find = { { .type = SYMBOL_FIND_DISASM, .disasm = &CrewMemberFactory_OnLoop_trace }, { 0 } }
};

DisasmTrace WorldManager_ClearLocation_trace = {
    .c    = DTRACE_ADDR,
    .csym = &SYM(WorldManager_ClearLocation),
    .ops  = { { DT_OP(SKIP), .imin = 8, .imax = 15 },
             { I_CALL },   // CALL SpaceManager::Clear
              { I_CMP,
                .argf = { ARG_PTRSIZE, ARG_ADDR },
                .args = { { .ptrsize = 1 }, { .addr = 0 } } },
             { I_JNZ },
             { DT_OP(SKIP), .imin = 0, .imax = 4 },
             { I_MOV,
                .argf   = { ARG_REG, ARG_ADDR },
                .args   = { { REG_ECX } },
                .argsym = { 0, &SYM(CrewMemberFactory_Factory) } },
             { DT_OP(SKIP), .imin = 0, .imax = 2 },
             { DT_OP(CALL) },
             { I_PUSH, .outip = DT_OUT_SYM1 },   // CrewMemberFactory::RemoveExcessCrew
              { DT_OP(SKIP), .imin = 4, .imax = 9 },
             { I_SUB, .argf = { ARG_REG }, .args = { { REG_ESP } } },
             { I_MOV,
                .argf   = { 0, ARG_REG },
                .args   = { { 0 }, { REG_ECX } },
                .argout = { 0, DT_OUT_SYM2 } },   // this->crewMembers.begin()
              { DT_OP(FINISH) } },
    .out  = { &SYM(CrewMemberFactory_RemoveExcessCrew),   // DT_OUT_SYM1
              &SYM(CrewMemberFactory_crewMembers_offset) }
};

Symbol SYM(CrewMemberFactory_RemoveExcessCrew) = {
    SYMNAME("CrewMemberFactory::RemoveExcessCrew"),
    .find = { { .type = SYMBOL_FIND_DISASM, .disasm = &WorldManager_ClearLocation_trace },
             { .type = SYMBOL_FIND_EXPORT,
                .name = "_ZN17CrewMemberFactory16RemoveExcessCrewEv" },
             { 0 } }
};

Symbol SYM(CrewMemberFactory_crewMembers_offset) = {
    SYMNAME("CrewMemberFactory->crewMembers"),
    .find = { { .type = SYMBOL_FIND_DISASM, .disasm = &WorldManager_ClearLocation_trace }, { 0 } }
};

DisasmTrace CrewEquipBox_RemoveItem_trace = {
    .c    = DTRACE_VTABLE,
    .cstr = "12CrewEquipBox",
    .ops  = { { I_PUSH, .outip = DT_OUT_SYM1 },
             { DT_OP(SKIP), .imin = 7, .imax = 12 },
             { I_MOV,
                .argf = { ARG_REG, ARG_REG },
                .args = { { REG_ECX }, { REG_ECX } } },   // this->item.pCrew
              { I_TEST },
             { I_JZ },
             { I_CMP,
                .argf = { ARG_PTRSIZE, ARG_ADDR },
                .args = { { .ptrsize = 1 }, { .addr = 0 } } },   // is the name being edited
              { I_JNZ },
             { I_MOV, .argf = { ARG_REG, ARG_ADDR }, .args = { { REG_ESP }, { .addr = 1 } } },
             { I_CALL, .argout = { DT_OUT_SYM2 } },   // CALL CrewMember::Kill(true)
              { I_MOV,
                .argf   = { ARG_REG },
                .args   = { { REG_ECX } },
                .argout = { 0, DT_OUT_SYM3 } },       // static CrewMemberFactory instance
              { DT_OP(SKIP), .imin = 0, .imax = 2 },
             { I_CALL, .argout = { DT_OUT_SYM4 } },   // CALL CrewMemberFactory::OnLoop
              { DT_OP(FINISH) } },
    .out  = { &SYM(CrewEquipBox_RemoveItem),          // DT_OUT_SYM1
              &SYM(CrewMember_Kill),                  // DT_OUT_SYM2
              &SYM(CrewMemberFactory_Factory),        // DT_OUT_SYM3
              &SYM(CrewMemberFactory_OnLoop) }
};

Symbol SYM(CrewEquipBox_RemoveItem) = {
    SYMNAME("CrewEquipBox::RemoveItem"),
    .find = { { .type = SYMBOL_FIND_DISASM, .disasm = &CrewEquipBox_RemoveItem_trace },
             { .type = SYMBOL_FIND_EXPORT, .name = "_ZN12CrewEquipBox10RemoveItemEv" },
             { 0 } }
};
FuncInfo FUNCINFO(CrewEquipBox_RemoveItem) = {
    .nargs   = 1,
    .stdcall = true,
    .args    = { { 4, ARG_PTR, REG_ECX, false } },
    .rettype = RET_VOID
};

Symbol SYM(CrewMember_Kill) = {
    SYMNAME("CrewMember::Kill"),
    .find = { { .type = SYMBOL_FIND_DISASM, .disasm = &CrewEquipBox_RemoveItem_trace },
             { .type = SYMBOL_FIND_EXPORT, .name = "_ZN10CrewMember4KillEb" },
             { 0 } }
};

Symbol SYM(CrewMemberFactory_Factory) = {
    SYMNAME("CrewMemberFactory::Factory"),
    .find = { { .type = SYMBOL_FIND_DISASM, .disasm = &CrewEquipBox_RemoveItem_trace }, { 0 } }
};

Symbol SYM(CrewMemberFactory_OnLoop) = {
    SYMNAME("CrewMemberFactory::OnLoop"),
    .find = { { .type = SYMBOL_FIND_DISASM, .disasm = &CrewEquipBox_RemoveItem_trace },
             { .type = SYMBOL_FIND_EXPORT, .name = "_ZN17CrewMemberFactory6OnLoopEv" },
             { 0 } }
};

// Anything but full health, or something that will soon take some of it
DisasmTrace CrewMember_CanHeal_trace = {
    .c    = DTRACE_VTABLE,
    .cstr = "10CrewMember",
    .ops  = { { I_MOVSS,
                .argf   = { 0, ARG_REG },
                .args   = { { 0 }, { REG_ECX } },
                .argout = { 0, DT_OUT_SYM2 },
                .outip  = DT_OUT_SYM1 },   // this->health.first
             { I_UCOMISS },                // health.second
             { I_JP },
             { I_JNZ },
             { I_PUSH },
             { I_MOV },
             { I_PUSH },
             { I_MOV,
                .argf   = { 0, ARG_REG },
                .args   = { { 0 }, { REG_ECX } },
                .argcap = { DT_CAPTURE1 } },   // the register that keeps this
             { I_AND },
             { I_CMP,
                .argf   = { ARG_REG, ARG_ADDR },
                .args   = { { REG_ECX }, { .addr = 0 } },
                .argout = { DT_OUT_SYM3 } },   // this->bSuffocating
             { I_JNZ },
             { I_MOV,
                .argf   = { 0, ARG_REG },
                .argcap = { 0, DT_MATCH1 },
                .argout = { 0, DT_OUT_SYM4 } },   // this->iOnFire > 0
             { I_TEST },
             { DT_OP(JMP), .inst = I_JLE },
             { I_MOVZX,
                .argf   = { 0, ARG_REG },
                .argcap = { 0, DT_MATCH1 },
                .argout = { 0, DT_OUT_SYM5 } },   // this->bFighting
             { I_TEST },
             { DT_OP(FINISH) } },
    .out  = { &SYM(CrewMember_CanHeal),
              &SYM(CrewMember_health_offset),
              &SYM(CrewMember_bSuffocating_offset),
              &SYM(CrewMember_iOnFire_offset),
              &SYM(CrewMember_bFighting_offset) }
};

Symbol SYM(CrewMember_CanHeal) = {
    SYMNAME("CrewMember::CanHeal"),
    .find = { { .type = SYMBOL_FIND_DISASM, .disasm = &CrewMember_CanHeal_trace }, { 0 } }
};

Symbol SYM(CrewMember_health_offset) = {
    SYMNAME("CrewMember->health"),
    .find = { { .type = SYMBOL_FIND_DISASM, .disasm = &CrewMember_CanHeal_trace }, { 0 } }
};

Symbol SYM(CrewMember_bSuffocating_offset) = {
    SYMNAME("CrewMember->bSuffocating"),
    .find = { { .type = SYMBOL_FIND_DISASM, .disasm = &CrewMember_CanHeal_trace }, { 0 } }
};

Symbol SYM(CrewMember_iOnFire_offset) = {
    SYMNAME("CrewMember->iOnFire"),
    .find = { { .type = SYMBOL_FIND_DISASM, .disasm = &CrewMember_CanHeal_trace }, { 0 } }
};

Symbol SYM(CrewMember_bFighting_offset) = {
    SYMNAME("CrewMember->bFighting"),
    .find = { { .type = SYMBOL_FIND_DISASM, .disasm = &CrewMember_CanHeal_trace }, { 0 } }
};

// return iRoomId == roomId;
DisasmTrace CrewMember_InsideRoom_trace = {
    .c    = DTRACE_VTABLE,
    .cstr = "10CrewMember",
    .ops  = { { I_MOV,
                .argf  = { 0, ARG_REG },
                .args  = { { 0 }, { REG_ESP } },
                .outip = DT_OUT_SYM1 },   // roomId
             { I_CMP,
                .argf   = { ARG_REG },
                .args   = { { REG_ECX } },
                .argout = { DT_OUT_SYM2 } },   // this->iRoomId
             { I_SETZ },
             { I_RETN },
             { DT_OP(FINISH) } },
    .out  = { &SYM(CrewMember_InsideRoom),
              &SYM(CrewMember_iRoomId_offset) }
};

Symbol SYM(CrewMember_InsideRoom) = {
    SYMNAME("CrewMember::InsideRoom"),
    .find = { { .type = SYMBOL_FIND_DISASM, .disasm = &CrewMember_InsideRoom_trace }, { 0 } }
};

Symbol SYM(CrewMember_iRoomId_offset) = {
    SYMNAME("CrewMember->iRoomId"),
    .find = { { .type = SYMBOL_FIND_DISASM, .disasm = &CrewMember_InsideRoom_trace }, { 0 } }
};

// return iShipId == 0 && !IsDead() && !bMindControlled;
DisasmTrace CrewMember_GetControllable_trace = {
    .c    = DTRACE_VTABLE,
    .cstr = "10CrewMember",
    .ops  = { { I_MOV,
                .argf  = { 0, ARG_REG },
                .args  = { { 0 }, { REG_ECX } },
                .outip = DT_OUT_SYM1 },   // this->iShipId
             { I_TEST },
             { DT_OP(JMP), .inst = I_JZ },
             { DT_OP(SKIP), .imin = 8, .imax = 10 },
             { I_MOVZX,
                .argf   = { 0, ARG_ADDR },
                .argsym = { 0, &SYM(CrewMember_bDead_offset) } },   // IsDead is inlined
             { I_TEST },
             { I_JNZ },
             { I_MOVZX, .argout = { 0, DT_OUT_SYM2 } },   // this->bMindControlled
             { DT_OP(FINISH) } },
    .out  = { &SYM(CrewMember_GetControllable),
              &SYM(CrewMember_bMindControlled_offset) }
};

Symbol SYM(CrewMember_GetControllable) = {
    SYMNAME("CrewMember::GetControllable"),
    .find = { { .type = SYMBOL_FIND_DISASM, .disasm = &CrewMember_GetControllable_trace }, { 0 } }
};

Symbol SYM(CrewMember_bMindControlled_offset) = {
    SYMNAME("CrewMember->bMindControlled"),
    .find = { { .type = SYMBOL_FIND_DISASM, .disasm = &CrewMember_GetControllable_trace }, { 0 } }
};

// currentShipId = shipId; crewAnim->currentShipId = shipId;
DisasmTrace CrewMember_SetCurrentShip_trace = {
    .c    = DTRACE_FUNCS,
    .ops  = { { I_MOV,
                .argf  = { 0, ARG_REG },
                .args  = { { 0 }, { REG_ESP } },
                .outip = DT_OUT_SYM1 },                                             // shipId
             { I_MOV, .argf = { 0, ARG_REG }, .args = { { 0 }, { REG_ECX } } },   // this->crewAnim
             { I_MOV,
                .argf   = { ARG_REG, ARG_REG },
                .args   = { { REG_ECX }, { REG_EAX } },
                .argout = { DT_OUT_SYM2 } },   // this->currentShipId
             { I_MOV, .argf = { ARG_REG, ARG_REG }, .args = { { REG_EDX }, { REG_EAX } } },
             { I_RETN },
             { DT_OP(FINISH) } },
    .out  = { &SYM(CrewMember_SetCurrentShip),
              &SYM(CrewMember_currentShipId_offset) }
};

Symbol SYM(CrewMember_SetCurrentShip) = {
    SYMNAME("CrewMember::SetCurrentShip"),
    .find = { { .type = SYMBOL_FIND_DISASM, .disasm = &CrewMember_SetCurrentShip_trace }, { 0 } }
};

Symbol SYM(CrewMember_currentShipId_offset) = {
    SYMNAME("CrewMember->currentShipId"),
    .find = { { .type = SYMBOL_FIND_DISASM, .disasm = &CrewMember_SetCurrentShip_trace }, { 0 } }
};
