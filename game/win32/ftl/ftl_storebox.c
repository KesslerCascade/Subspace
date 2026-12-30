#include "ftl/achievementtracker.h"
#include "ftl/settings.h"
#include "ftl/shipmanager.h"
#include "ftl/soundcontrol.h"
#include "ftl/storebox.h"
#include "hook/disasmtrace.h"

DisasmTrace StoreBox_Purchase_trace = {
    .c    = DTRACE_CALLS,
    .csym = &SYM(ShipManager_ModifyScrapCount),
    .mod  = DTRACE_MOD_FUNCSTART,
    .ops  = { { I_PUSH, .outip = DT_OUT_SYM1 },
             { DT_OP(SKIP), .imin = 0, .imax = 20 },
             { I_MOV,
                .argf = { 0, ARG_ADDR },
                .args = { { 0 }, { .addr = 0x7562 } } },   // 62 75 = 'bu' from 'buy'
              { DT_OP(SKIP), .imin = 0, .imax = 24 },
             { I_MOV,
                .argf = { ARG_MATCH, ARG_ADDR },
                .args = { { REG_ESP, .idx = REG_UNDEF, .disp = 4 },
                          { .addr = 0xbf800000 } } },   // -1.0f, the volume for PlaySoundMix
              { DT_OP(SKIP), .imin = 8, .imax = 24 },
             { I_MOV,
                .argf = { 0, ARG_ADDR },
                .args = { { 0 }, { .addr = 0x726f7473 } } },   // 'stor' from 'store_purchase'
              { DT_OP(SKIP), .imin = 2, .imax = 10 },
             { I_CALL, .argout = { DT_OUT_SYM2 } },           // CALL AchievementTracker::SetFlag
              { DT_OP(SKIP), .imin = 6, .imax = 18 },
             { I_CALL, .argf = { ARG_ADDR }, .argsym = { &SYM(ShipManager_ModifyScrapCount) } },
             { DT_OP(FINISH) } },
    .out  = { &SYM(StoreBox_Purchase),   // DT_OUT_SYM1
              &SYM(AchievementTracker_SetFlag) }
};

// The buying sound of StoreBox::Purchase, where it's a virtual function of an interface:
// ISoundControl::Ref()->PlaySoundMix("buy", -1.0f, false)
DisasmTrace StoreBox_Purchase_sound_trace = {
    .c    = DTRACE_ADDR,
    .csym = &SYM(StoreBox_Purchase),
    .ops  = { { DT_OP(SKIP), .imin = 5, .imax = 25 },
             { I_CALL, .argf = { ARG_ADDR }, .argsym = { &SYM(ISoundControl_Ref) } },
             { DT_OP(SKIP), .imin = 0, .imax = 6 },
             { I_MOV,
                .argf   = { 0, ARG_MATCH },
                .args   = { { 0 }, { REG_EAX, .idx = REG_UNDEF } },
                .argcap = { DT_CAPTURE1 } },   // virtual table
              { DT_OP(SKIP), .imin = 0, .imax = 16 },
             { I_MOV,
                .argf   = { 0, ARG_REG },
                .argcap = { DT_CAPTURE2, DT_MATCH1 },
                .argout = { 0, DT_OUT_SYM1 } },   // function
              { DT_OP(SKIP), .imin = 0, .imax = 16 },
             { I_CALL,
                .argf   = { ARG_MATCH },
                .argcap = { DT_MATCH2 } },   // CALL ISoundControl->PlaySoundMix
              { DT_OP(FINISH) } },
    .out  = { &SYM(ISoundControl_vtable_PlaySoundMix_offset) }
};

// the same, called through the table without loading the function first
DisasmTrace StoreBox_Purchase_sound_trace_2 = {
    .c    = DTRACE_ADDR,
    .csym = &SYM(StoreBox_Purchase),
    .ops  = { { DT_OP(SKIP), .imin = 5, .imax = 25 },
             { I_CALL, .argf = { ARG_ADDR }, .argsym = { &SYM(ISoundControl_Ref) } },
             { DT_OP(SKIP), .imin = 0, .imax = 6 },
             { I_MOV,
                .argf   = { 0, ARG_MATCH },
                .args   = { { 0 }, { REG_EAX, .idx = REG_UNDEF } } },   // virtual table
              { DT_OP(SKIP), .imin = 0, .imax = 24 },
             { I_CALL,
                .argf   = { ARG_PTRSIZE },
                .args   = { { .ptrsize = 4 } },
                .argout = { DT_OUT_SYM1 } },   // CALL ISoundControl->PlaySoundMix
              { DT_OP(FINISH) } },
    .out  = { &SYM(ISoundControl_vtable_PlaySoundMix_offset) }
};

Symbol SYM(StoreBox_Purchase) = {
    SYMNAME("StoreBox::Purchase"),
    .find = { { .type = SYMBOL_FIND_DISASM, .disasm = &StoreBox_Purchase_trace },
             { .type = SYMBOL_FIND_EXPORT, .name = "_ZN8StoreBox8PurchaseEv" },
             { 0 } }
};

FuncInfo FUNCINFO(StoreBox_Purchase) = { .nargs   = 1,
                                         .stdcall = true,
                                         .args    = { { 4, ARG_PTR, REG_ECX, false } },
                                         .rettype = RET_VOID };

DisasmTrace ItemStoreBox_Purchase_trace = {
    .c    = DTRACE_CALLS,
    .csym = &SYM(ShipManager_AddItem),
    .mod  = DTRACE_MOD_FUNCSTART,
    .ops  = { { I_PUSH, .outip = DT_OUT_SYM1 },
             { DT_OP(SKIP), .imin = 12, .imax = 28 },
             { I_MOV,
                .argf = { ARG_MATCH, ARG_ADDR },
                .args = { { REG_ESP, .idx = REG_UNDEF, .disp = 4 },
                          { .addr = 0xbf800000 } } },   // -1.0f, the volume for PlaySoundMix
              { DT_OP(SKIP), .imin = 8, .imax = 24 },
             { I_MOV,
                .argf = { 0, ARG_ADDR },
                .args = { { 0 }, { .addr = 0x726f7473 } } },   // 'stor' from 'store_purchase'
              { DT_OP(SKIP), .imin = 2, .imax = 10 },
             { I_CALL, .argout = { DT_OUT_SYM2 } },           // CALL AchievementTracker::SetFlag
              { DT_OP(SKIP), .imin = 6, .imax = 18 },
             { I_CALL, .argf = { ARG_ADDR }, .argsym = { &SYM(ShipManager_ModifyScrapCount) } },
             { DT_OP(FINISH) } },
    .out  = { &SYM(ItemStoreBox_Purchase) }
};

// alternate version for builds (1.6.8, 1.6.9) that don't inline the StoreBox::Purchase call
DisasmTrace ItemStoreBox_Purchase_trace_2 = {
    .c    = DTRACE_CALLS,
    .csym = &SYM(ShipManager_AddItem),
    .mod  = DTRACE_MOD_FUNCSTART,
    .ops  = { { I_PUSH, .outip = DT_OUT_SYM1 },
             { DT_OP(SKIP), .imin = 7, .imax = 15 },
             { I_CALL, .argf = { ARG_ADDR }, .argsym = { &SYM(StoreBox_Purchase) } },
             { DT_OP(SKIP), .imin = 0, .imax = 6 },
             { I_CALL, .argf = { ARG_ADDR }, .argsym = { &SYM(ShipManager_AddItem) } },
             { DT_OP(FINISH) } },
    .out  = { &SYM(ItemStoreBox_Purchase) }
};

Symbol SYM(ItemStoreBox_Purchase) = {
    SYMNAME("ItemStoreBox::Purchase"),
    .find = { { .type = SYMBOL_FIND_DISASM, .disasm = &ItemStoreBox_Purchase_trace },
             { .type = SYMBOL_FIND_DISASM, .disasm = &ItemStoreBox_Purchase_trace_2 },
             { .type = SYMBOL_FIND_EXPORT, .name = "_ZN12ItemStoreBox8PurchaseEv" },
             { 0 } }
};

FuncInfo FUNCINFO(ItemStoreBox_Purchase) = {
    .nargs   = 1,
    .stdcall = true,
    .args    = { { 4, ARG_PTR, REG_ECX, false } },
    .rettype = RET_VOID
};

Symbol SYM(AugmentStoreBox_Purchase) = {
    SYMNAME("AugmentStoreBox::Purchase"),
    .find = { { .type     = SYMBOL_FIND_VIRTUAL,
                .cls      = "15AugmentStoreBox",
                .basecls  = "8StoreBox",
                .basefunc = &SYM(StoreBox_Purchase) },
             { .type = SYMBOL_FIND_EXPORT, .name = "_ZN15AugmentStoreBox8PurchaseEv" },
             { 0 } }
};
FuncInfo FUNCINFO(AugmentStoreBox_Purchase) = {
    .nargs   = 1,
    .stdcall = true,
    .args    = { { 4, ARG_PTR, REG_ECX, false } },
    .rettype = RET_VOID
};

Symbol SYM(CrewStoreBox_Purchase) = {
    SYMNAME("CrewStoreBox::Purchase"),
    .find = { { .type     = SYMBOL_FIND_VIRTUAL,
                .cls      = "12CrewStoreBox",
                .basecls  = "8StoreBox",
                .basefunc = &SYM(StoreBox_Purchase) },
             { .type = SYMBOL_FIND_EXPORT, .name = "_ZN12CrewStoreBox8PurchaseEv" },
             { 0 } }
};
FuncInfo FUNCINFO(CrewStoreBox_Purchase) = {
    .nargs   = 1,
    .stdcall = true,
    .args    = { { 4, ARG_PTR, REG_ECX, false } },
    .rettype = RET_VOID
};

Symbol SYM(DroneStoreBox_Purchase) = {
    SYMNAME("DroneStoreBox::Purchase"),
    .find = { { .type     = SYMBOL_FIND_VIRTUAL,
                .cls      = "13DroneStoreBox",
                .basecls  = "8StoreBox",
                .basefunc = &SYM(StoreBox_Purchase) },
             { .type = SYMBOL_FIND_EXPORT, .name = "_ZN13DroneStoreBox8PurchaseEv" },
             { 0 } }
};
FuncInfo FUNCINFO(DroneStoreBox_Purchase) = {
    .nargs   = 1,
    .stdcall = true,
    .args    = { { 4, ARG_PTR, REG_ECX, false } },
    .rettype = RET_VOID
};

Symbol SYM(RepairStoreBox_Purchase) = {
    SYMNAME("RepairStoreBox::Purchase"),
    .find = { { .type     = SYMBOL_FIND_VIRTUAL,
                .cls      = "14RepairStoreBox",
                .basecls  = "8StoreBox",
                .basefunc = &SYM(StoreBox_Purchase) },
             { .type = SYMBOL_FIND_EXPORT, .name = "_ZN14RepairStoreBox8PurchaseEv" },
             { 0 } }
};
FuncInfo FUNCINFO(RepairStoreBox_Purchase) = {
    .nargs   = 1,
    .stdcall = true,
    .args    = { { 4, ARG_PTR, REG_ECX, false } },
    .rettype = RET_VOID
};

Symbol SYM(SystemStoreBox_Purchase) = {
    SYMNAME("SystemStoreBox::Purchase"),
    .find = { { .type     = SYMBOL_FIND_VIRTUAL,
                .cls      = "14SystemStoreBox",
                .basecls  = "8StoreBox",
                .basefunc = &SYM(StoreBox_Purchase) },
             { .type = SYMBOL_FIND_EXPORT, .name = "_ZN14SystemStoreBox8PurchaseEv" },
             { 0 } }
};
FuncInfo FUNCINFO(SystemStoreBox_Purchase) = {
    .nargs   = 1,
    .stdcall = true,
    .args    = { { 4, ARG_PTR, REG_ECX, false } },
    .rettype = RET_VOID
};

Symbol SYM(WeaponStoreBox_Purchase) = {
    SYMNAME("WeaponStoreBox::Purchase"),
    .find = { { .type     = SYMBOL_FIND_VIRTUAL,
                .cls      = "14WeaponStoreBox",
                .basecls  = "8StoreBox",
                .basefunc = &SYM(StoreBox_Purchase) },
             { .type = SYMBOL_FIND_EXPORT, .name = "_ZN14WeaponStoreBox8PurchaseEv" },
             { 0 } }
};
FuncInfo FUNCINFO(WeaponStoreBox_Purchase) = {
    .nargs   = 1,
    .stdcall = true,
    .args    = { { 4, ARG_PTR, REG_ECX, false } },
    .rettype = RET_VOID
};

DisasmTrace SystemStoreBox_Confirm_trace = {
    .c    = DTRACE_VTABLE,
    .cstr = "14SystemStoreBox",
    .ops  = { { I_PUSH, .outip = DT_OUT_SYM1 },
             { DT_OP(SKIP), .imin = 8, .imax = 14 },
             { I_CMP,
                .argf = { ARG_PTRSIZE, ARG_ADDR },
                .args = { { .ptrsize = 1 }, { .addr = 0 } } },   // if (!val)
              { I_JNZ },
             { I_MOV,
                .argf = { ARG_PTRSIZE, ARG_ADDR },
                .args = { { .ptrsize = 1 }, { .addr = 0 } } },   // this->bConfirming = false
              { DT_OP(SKIP), .imin = 5, .imax = 9 },
             { I_RETN, .argf = { ARG_ADDR }, .args = { { .addr = 4 } } },   // one argument
              { DT_OP(FINISH) } },
    .out  = { &SYM(SystemStoreBox_Confirm) }
};

Symbol SYM(SystemStoreBox_Confirm) = {
    SYMNAME("SystemStoreBox::Confirm"),
    .find = { { .type = SYMBOL_FIND_DISASM, .disasm = &SystemStoreBox_Confirm_trace },
             { .type = SYMBOL_FIND_EXPORT, .name = "_ZN14SystemStoreBox7ConfirmEb" },
             { 0 } }
};
FuncInfo FUNCINFO(SystemStoreBox_Confirm) = {
    .nargs   = 2,
    .stdcall = true,
    .args    = { { 4, ARG_PTR, REG_ECX, false }, { 4, ARG_INT, 0, true } },
    .rettype = RET_VOID
};

DisasmTrace CrewStoreBox_SetInfoBox_trace = {
    .c    = DTRACE_VTABLE,
    .cstr = "12CrewStoreBox",
    .ops  = { { I_PUSH },
             { I_MOV,
                .argf   = { 0, ARG_REG },
                .args   = { { 0 }, { REG_ECX } },
                .argcap = { DT_CAPTURE1 } },   // this
              { I_ADD,
                .argf   = { ARG_REG },
                .argcap = { DT_MATCH1 },
                .argout = { 0, DT_OUT_SYM1 } },   // &this->blueprint
              { DT_OP(SKIP), .imin = 5, .imax = 12 },
             { I_MOV,
                .argf   = { ARG_REG, ARG_REG },
                .args   = { { REG_ESP } },
                .argcap = { 0, DT_MATCH1 } },
             { DT_OP(SKIP), .imin = 0, .imax = 4 },
             { I_CALL },   // CALL InfoBox::SetBlueprint
              { DT_OP(FINISH) } },
    .out  = { &SYM(CrewStoreBox_blueprint_offset) }
};

Symbol SYM(CrewStoreBox_blueprint_offset) = {
    SYMNAME("CrewStoreBox->blueprint"),
    .find = { { .type = SYMBOL_FIND_DISASM, .disasm = &CrewStoreBox_SetInfoBox_trace }, { 0 } }
};

DisasmTrace Store_CreateStoreBoxes_trace = {
    .c    = DTRACE_CALLS,
    .csym = &SYM(Settings_GetDlcEnabled),
    .mod  = DTRACE_MOD_FUNCSTART,
    .ops  = { { DT_OP(NOOP), .outip = DT_OUT_SYM1 },
             { DT_OP(SKIP), .imin = 10, .imax = 20 },
             { I_CALL, .argf = { ARG_ADDR }, .argsym = { &SYM(Settings_GetDlcEnabled) } },
             { DT_OP(SKIP), .imin = 0, .imax = 2 },
             { I_CMP, .argf = { 0, ARG_ADDR }, .args = { { 0 }, { .addr = 1 } } },
             { DT_OP(SKIP), .imin = 4, .imax = 12 },
             { I_CMP, .argf = { 0, ARG_ADDR }, .args = { { 0 }, { .addr = 4 } } },
             { I_JA },              // switch (type), which has five cases
              { DT_OP(JMPTBL) },
             { DT_OP(FINISH) } },
    .out  = { &SYM(Store_CreateStoreBoxes) }
};

Symbol SYM(Store_CreateStoreBoxes) = {
    SYMNAME("Store::CreateStoreBoxes"),
    .find = { { .type = SYMBOL_FIND_DISASM, .disasm = &Store_CreateStoreBoxes_trace },
             { .type = SYMBOL_FIND_EXPORT, .name = "_ZN5Store16CreateStoreBoxesEiP9Equipment" },
             { 0 } }
};
FuncInfo FUNCINFO(Store_CreateStoreBoxes) = {
    .nargs   = 3,
    .stdcall = true,
    .args    = { { 4, ARG_PTR, REG_ECX, false }, { 4, ARG_INT, 0, true }, { 4, ARG_PTR, 0, true } },
    .rettype = RET_VOID
};

DisasmTrace Store_OnInit_trace = {
    .c    = DTRACE_CALLS,
    .csym = &SYM(Store_CreateStoreBoxes),
    .mod  = DTRACE_MOD_FUNCSTART,
    .ops  = { { DT_OP(NOOP), .outip = DT_OUT_SYM1 },
             { DT_OP(SKIP), .imin = 90, .imax = 145 },
             // the sections after the last one, types[sectionCount] and on
             { I_MOV,
                .argf = { ARG_PTRSIZE, ARG_ADDR },
                .args = { { .ptrsize = 4 }, { .addr = STORE_SECTION_NONE } },
                .argout = { DT_OUT_SYM2 } },
              { DT_OP(SKIP), .imin = 1, .imax = 4 },
             { I_MOV,
                .argf = { ARG_PTRSIZE, ARG_ADDR },
                .args = { { .ptrsize = 4 }, { .addr = STORE_SECTION_NONE } } },
              { DT_OP(SKIP), .imin = 1, .imax = 4 },
             { I_MOV,
                .argf = { ARG_PTRSIZE, ARG_ADDR },
                .args = { { .ptrsize = 4 }, { .addr = STORE_SECTION_NONE } } },
              { DT_OP(SKIP), .imin = 1, .imax = 4 },
             { I_MOV,
                .argf = { ARG_PTRSIZE, ARG_ADDR },
                .args = { { .ptrsize = 4 }, { .addr = STORE_SECTION_NONE } } },
              { DT_OP(FINISH) } },
    .out  = { &SYM(Store_OnInit), &SYM(Store_types_offset) }
};

Symbol SYM(Store_OnInit) = {
    SYMNAME("Store::OnInit"),
    .find = { { .type = SYMBOL_FIND_DISASM, .disasm = &Store_OnInit_trace },
             { .type = SYMBOL_FIND_EXPORT, .name = "_ZN5Store6OnInitEP11ShipManagerP9Equipmenti" },
             { 0 } }
};
FuncInfo FUNCINFO(Store_OnInit) = {
    .nargs   = 4,
    .stdcall = true,
    .args    = { { 4, ARG_PTR, REG_ECX, false },
                { 4, ARG_PTR, 0, true },
                { 4, ARG_PTR, 0, true },
                { 4, ARG_INT, 0, true } },
    .rettype = RET_VOID
};

Symbol SYM(Store_types_offset) = {
    SYMNAME("Store->types"),
    .find = { { .type = SYMBOL_FIND_DISASM, .disasm = &Store_OnInit_trace }, { 0 } }
};
