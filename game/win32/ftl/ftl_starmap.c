#include "ftl/commandgui.h"
#include "ftl/eventgenerator.h"
#include "ftl/globals.h"
#include "ftl/graphics/freetype.h"
#include "ftl/location.h"
#include "ftl/misc.h"
#include "ftl/starmap.h"
#include "ftl/worldmanager.h"
#include "hook/disasmtrace.h"

DisasmTrace StarMap_OnRender_sector_title_trace = {
    .c    = DTRACE_STRREFS,
    .cstr = "sector_title",
    .ops  = { { DT_OP(SKIP), .imin = 14, .imax = 25 },
             { I_MOVSS },
             { I_PXOR },
             { I_CVTSI2SS },
             { I_MOVSS },
             { I_CALL, .argout = { DT_OUT_SYM1 } },
             { DT_OP(SKIP), .imin = 2, .imax = 6 },
             { I_CALL, .argf = { ARG_MATCH }, .argsym = { &SYM(operator_delete) } },
             { DT_OP(SKIP), .imin = 4, .imax = 8 },
             { I_CALL, .argf = { ARG_MATCH }, .argsym = { &SYM(operator_delete) } },
             { DT_OP(SKIP), .imin = 0, .imax = 4 },
             { I_MOV, .argf = { 0, ARG_MATCH }, .argstr = { 0, "sector_legend_civilian" } },
             { DT_OP(FINISH) } },
    .out  = { &SYM(freetype_easy_print) }
};

DisasmTrace StarMap_StartSecretSector_trace = {
    .c    = DTRACE_STRREFS,
    .cstr = "ACH_ROCK_CRYSTAL",
    .mod  = DTRACE_MOD_FUNCSTART,
    .ops  = { { DT_OP(NOOP), .outip = DT_OUT_SYM1 },
             { DT_OP(SKIP), .imin = 8, .imax = 18 },
             { I_MOV,
                .argf   = { 0, ARG_REG },
                .args   = { { 0 }, { REG_ECX } },
                .argcap = { DT_CAPTURE1 },
                .argout = { 0, DT_OUT_SYM2 } },   // get secretSector
              { DT_OP(SKIP), .imin = 0, .imax = 2 },
             { I_MOV,
                .argf   = { ARG_REG, ARG_ADDR },
                .args   = { { REG_ECX }, { .addr = 1 } },
                .argout = { DT_OUT_SYM3 } },   // set bSecretSector
              { DT_OP(SKIP), .imin = 0, .imax = 4 },
             { I_MOV,
                .argf   = { ARG_REG, ARG_MATCH },
                .args   = { { REG_ECX } },
                .argcap = { 0, DT_MATCH1 },
                .argout = { DT_OUT_SYM4 } },   // set currentSector to secretSector
              { DT_OP(FINISH) } },
    .out  = { &SYM(StarMap_StartSecretSector),
             &SYM(StarMap_secretSector_offset),
             &SYM(StarMap_bSecretSector_offset),
             &SYM(StarMap_currentSector_offset) }
};

Symbol SYM(StarMap_StartSecretSector) = {
    SYMNAME("StarMap::StartSecretSector"),
    .find = { { .type = SYMBOL_FIND_DISASM, .disasm = &StarMap_StartSecretSector_trace },
             { .type = SYMBOL_FIND_EXPORT, .name = "_ZN7StarMap17StartSecretSectorEv" },
             { 0 } }
};
FuncInfo FUNCINFO(StarMap_StartSecretSector) = {
    .nargs   = 1,
    .stdcall = true,
    .args    = { { 4, ARG_PTR, REG_ECX, false } },
    .rettype = RET_VOID
};

Symbol SYM(StarMap_currentSector_offset) = {
    SYMNAME("StarMap->currentSector"),
    .find = { { .type = SYMBOL_FIND_DISASM, .disasm = &StarMap_StartSecretSector_trace }, { 0 } }
};

Symbol SYM(StarMap_bSecretSector_offset) = {
    SYMNAME("StarMap->bSecretSector"),
    .find = { { .type = SYMBOL_FIND_DISASM, .disasm = &StarMap_StartSecretSector_trace }, { 0 } }
};
Symbol SYM(StarMap_secretSector_offset) = {
    SYMNAME("StarMap->secretSector"),
    .find = { { .type = SYMBOL_FIND_DISASM, .disasm = &StarMap_StartSecretSector_trace }, { 0 } }
};

// wow, how incredibly convenient that this is hardcoded
DisasmTrace StarMap_GenerateMap_Rock_Home_trace = {
    .c    = DTRACE_STRREFS,
    .cstr = "ROCK_HOME",
    .ops  = { { DT_OP(SKIP), .imin = 0, .imax = 2 },
             { I_LEA, .argf = { ARG_REG }, .args = { { REG_ECX } }, .argout = { 0, DT_OUT_SYM1 } },
             { DT_OP(FINISH) } },
    .out  = { &SYM(Sector_description_type_offset) }
};

Symbol SYM(Sector_description_type_offset) = {
    SYMNAME("Sector->description.type"),
    .find = { { .type = SYMBOL_FIND_DISASM, .disasm = &StarMap_GenerateMap_Rock_Home_trace },
             { 0 } }
};

DisasmTrace StarMap_GenerateMap_Rock_Crystal_Beacon_trace = {
    .c    = DTRACE_STRREFS,
    .cstr = "ROCK_CRYSTAL_BEACON",
    .ops  = { { I_MOV },
             { I_ADD, .argf = { ARG_REG }, .args = { { REG_ECX } }, .argout = { 0, DT_OUT_SYM1 } },
             { I_CALL },
             { DT_OP(FINISH) } },
    .out  = { &SYM(LocationEvent_eventName_offset) }
};

// this one is kind of annoying to find, easiest way is to just check every call to
// measurePrintLines for the right parameters
DisasmTrace StarMap_RenderSectorName_trace = {
    .c    = DTRACE_CALLS,
    .csym = &SYM(freetype_easy_measurePrintLines),
    .mod  = DTRACE_MOD_FUNCSTART,
    .ops  = { { DT_OP(NOOP), .outip = DT_OUT_SYM1 },
             { DT_OP(SKIP), .imin = 10, .imax = 18 },
             { I_CMP,
                .argf   = { ARG_PTRSIZE, ARG_ADDR },
                .args   = { { .ptrsize = 1 }, { .addr = 0 } },
                .argcap = { DT_CAPTURE1 } },   // if (sector->desc.shortName.isLiteral == false)
              { DT_OP(SKIP), .imin = 1, .imax = 9, .flow = DT_FLOW_JMP_BOTH },
             { I_LEA,
                .argf   = { 0, ARG_REG },
                .argcap = { 0, DT_MATCH1 },
                .argout = { 0, DT_OUT_SYM2 } },   // &(sector->description).shortName
              { DT_OP(SKIP), .imin = 0, .imax = 5 },
             { I_CALL },
             { DT_OP(SKIP),
                .imin = 200,
                .imax = 500 },   // check the original measurePrintLines CALL
              { I_MOV,
                .argf = { ARG_REG, ARG_ADDR },
                .args = { { REG_ESP }, { .addr = 0x00002710 } } },
             { I_MOV,
                .argf = { ARG_REG, ARG_ADDR },
                .args = { { REG_ESP }, { .addr = 0x40400000 } } },
             { I_MOV,
                .argf = { ARG_REG, ARG_ADDR },
                .args = { { REG_ESP }, { .addr = 0x40A00000 } } },
             { I_MOV,
                .argf = { ARG_REG, ARG_ADDR },
                .args = { { REG_ESP }, { .addr = 0x00000007 } } },
             { DT_OP(SKIP), .imin = 0, .imax = 5 },
             { I_CALL, .argf = { ARG_PTR }, .argsym = { &SYM(freetype_easy_measurePrintLines) } },
             { DT_OP(FINISH) } },
    .out  = { &SYM(StarMap_RenderSectorName), &SYM(Sector_description_shortName_offset) }
};

Symbol SYM(StarMap_RenderSectorName) = {
    SYMNAME("StarMap::RenderSectorName"),
    .find = { { .type = SYMBOL_FIND_DISASM, .disasm = &StarMap_RenderSectorName_trace },
             { .type = SYMBOL_FIND_EXPORT, "_ZN7StarMap16RenderSectorNameEP6Sector8GL_Color" },
             { 0 } }
};

Symbol SYM(Sector_description_shortName_offset) = {
    SYMNAME("Sector->description.shortName"),
    .find = { { .type = SYMBOL_FIND_DISASM, .disasm = &StarMap_RenderSectorName_trace }, { 0 } }
};

Symbol SYM(StarMap_NewGame) = {
    SYMNAME("StarMap::NewGame"),
    .find = { { .type = SYMBOL_FIND_DISASM, .disasm = &WorldManager_CreateNewGame_trace },
             { .type = SYMBOL_FIND_EXPORT, .name = "_ZN7StarMap7NewGameEb" },
             { 0 } }
};
FuncInfo FUNCINFO(StarMap_NewGame) = {
    .nargs   = 2,
    .stdcall = true,
    .args    = { { 4, ARG_PTR, REG_ECX, false }, { 4, ARG_INT, 0, true } },
    .rettype = RET_VOID
};

DisasmTrace StarMap_NewGame_trace = {
    .c    = DTRACE_ADDR,
    .csym = &SYM(StarMap_NewGame),
    .ops  = { { DT_OP(SKIP), .imin = 6, .imax = 14 },
             { I_MOV,
                .argf   = { 0, ARG_REG },
                .args   = { { 0 }, { REG_ECX } },
                .argcap = { DT_CAPTURE1 } },   // this pointer
              { DT_OP(SKIP), .imin = 20, .imax = 34 },
             { I_CMP, .argf = { ARG_ADDR }, .argsym = { &SYM(RNG_useSysRand) } },
             { DT_OP(SKIP), .imin = 0, .imax = 6, .flow = DT_FLOW_JMP_BOTH },
             { DT_OP(LABEL), .val = 1 },   // remember current position because we need to trace
              { DT_OP(CALL) },
             { DT_OP(SKIP), .imin = 0, .imax = 2 },
             { I_IMUL,
                .argf = { 0, 0, ARG_ADDR },
                .args = { { 0 }, { 0 }, { .addr = 0x5851f42d } } },   // magic LCG
              { DT_OP(SKIP), .imin = 0, .imax = 5 },
             { I_IMUL,
                .argf = { 0, 0, ARG_ADDR },
                .args = { { 0 }, { 0 }, { .addr = 0x4c957f2d } } },   // numbers
              { DT_OP(GOTO), .val = 1 },                              // go back into NewGame
              { I_CALL, .argout = { DT_OUT_SYM1 } },                  // CALL random32()
              { DT_OP(SKIP), .imin = 0, .imax = 6, .flow = DT_FLOW_JMP_UNCOND },
             { I_MOV,
                .argf   = { ARG_REG, ARG_REG },
                .argcap = { DT_MATCH1 },            // this [ +X ]
                .args   = { { 0 }, { REG_EAX } },   // random32 output
                .argout = { DT_OUT_SYM2 } },        // sectorMapSeed offset
              { DT_OP(SKIP), .imin = 3, .imax = 8 },
             { I_MOV,
                .argf   = { ARG_REG, ARG_MATCH },
                .args   = { { REG_ECX } },
                .argcap = { 0, DT_MATCH1 } },
             { I_CALL, .argout = { DT_OUT_SYM3 } },   // CALL GenerateSectorMap
              { DT_OP(SKIP), .imin = 4, .imax = 10 },
             { I_CALL, .argout = { DT_OUT_SYM4 } },   // CALL GenerateMap
              { DT_OP(FINISH) } },
    .out  = { &SYM(random32),                          // DT_OUT_SYM1
              &SYM(StarMap_sectorMapSeed_offset),      // DT_OUT_SYM2
              &SYM(StarMap_GenerateSectorMap),         // DT_OUT_SYM3
              &SYM(StarMap_GenerateMap) }
};

Symbol SYM(StarMap_GenerateSectorMap) = {
    SYMNAME("StarMap::GenerateSectorMap"),
    .find = { { .type = SYMBOL_FIND_DISASM, .disasm = &StarMap_NewGame_trace },
             { .type = SYMBOL_FIND_EXPORT, .name = "_ZN7StarMap17GenerateSectorMapEv" },
             { 0 } }
};
FuncInfo FUNCINFO(StarMap_GenerateSectorMap) = {
    .nargs   = 1,
    .stdcall = true,
    .args    = { { 4, ARG_PTR, REG_ECX, false } },
    .rettype = RET_VOID
};

Symbol SYM(StarMap_GenerateMap) = {
    SYMNAME("StarMap::GenerateMap"),
    .find = { { .type = SYMBOL_FIND_DISASM, .disasm = &StarMap_NewGame_trace },
             { .type = SYMBOL_FIND_EXPORT, .name = "_ZN7StarMap11GenerateMapEbb" },
             { 0 } }
};
FuncInfo FUNCINFO(StarMap_GenerateMap) = {
    .nargs   = 3,
    .stdcall = true,
    .args    = { { 4, ARG_PTR, REG_ECX, false }, { 4, ARG_INT, 0, true }, { 4, ARG_INT, 0, true } },
    .rettype = RET_PTR
};

Symbol SYM(StarMap_sectorMapSeed_offset) = {
    SYMNAME("StarMap->sectorMapSeed"),
    .find = { { .type = SYMBOL_FIND_DISASM, .disasm = &StarMap_NewGame_trace }, { 0 } }
};

DisasmTrace StarMap_GenerateMap_trace = {
    .c    = DTRACE_ADDR,
    .csym = &SYM(StarMap_GenerateMap),
    .ops  = { { DT_OP(SKIP), .imin = 8, .imax = 16 },
             { I_CMP,
                .argf = { ARG_PTRSIZE, ARG_ADDR },
                .args = { { .ptrsize = 1 }, { .addr = 0 } } },
             { DT_OP(SKIP), .imin = 0, .imax = 6 },
             { DT_OP(LABEL), .val = 1 },
             { I_JZ },
             { I_MOV,
                .argf   = { ARG_IGNORE, ARG_REG },
                .args   = { { 0 }, { REG_ECX } },
                .argcap = { 0, DT_CAPTURE1 },   // seed = this->currentSectorSeed
                .argout = { 0, DT_OUT_SYM1 } },
             { DT_OP(GOTO), .val = 1 },        // go back to JZ
              { DT_OP(JMP) },                   // follow JZ
              { DT_OP(SKIP), .imin = 1, .imax = 6, .flow = DT_FLOW_JMP_BOTH },
             { I_CALL, .argf = { ARG_ADDR }, .argsym = { &SYM(random32) } },
             { DT_OP(SKIP), .imin = 1, .imax = 4, .flow = DT_FLOW_JMP_UNCOND },
             { I_MOV,
                .argf   = { ARG_ADDR, ARG_REG },   // this->currentSectorSeed = seed
                .argcap = { DT_MATCH1 },
                .args   = { { 0 }, { REG_EAX } } },
             { DT_OP(FINISH) } },
    .out  = { &SYM(StarMap_currentSectorSeed_offset) }
};

Symbol SYM(StarMap_currentSectorSeed_offset) = {
    SYMNAME("StarMap->currentSectorSeed"),
    .find = { { .type = SYMBOL_FIND_DISASM, .disasm = &StarMap_GenerateMap_trace }, { 0 } }
};

static void StarMap_worldLevel_offset_find(addr_t addr, Symbol* sym, SymbolFind* find)
{
    if (symResolve(addr, WorldManager_starMap_offset) &&
        symResolve(addr, WorldManager_starMap_worldLevel_offset)) {
        sym->addr = SYM(WorldManager_starMap_worldLevel_offset).addr -
            SYM(WorldManager_starMap_offset).addr;
        sym->resolved = true;
    }
}

Symbol SYM(StarMap_worldLevel_offset) = {
    SYMNAME("StarMap->worldLevel"),
    .find = { { .type = SYMBOL_FIND_CUSTOM, .func = StarMap_worldLevel_offset_find }, { 0 } }
};

INITWRAP(StarMap_CheckGameOver);
Symbol SYM(StarMap_CheckGameOver) = {
    SYMNAME("StarMap::CheckGameOver"),
    .find = { { .type = SYMBOL_FIND_DISASM, .disasm = &CommandGui_CheckGameOver_trace },
             { .type = SYMBOL_FIND_DISASM, .disasm = &CommandGui_CheckGameOver_trace_2 },
             { .type = SYMBOL_FIND_EXPORT, .name = "_ZN7StarMap13CheckGameOverEv" },
             { 0 } }
};
FuncInfo FUNCINFO(StarMap_CheckGameOver) = {
    .nargs   = 1,
    .stdcall = true,
    .args    = { { 4, ARG_PTR, REG_ECX, false } },
    .rettype = RET_INT
};

Symbol SYM(StarMap_GetNewLocation) = {
    SYMNAME("StarMap::GetNewLocation"),
    .find = { { .type = SYMBOL_FIND_DISASM, .disasm = &CommandGui_OnLoop_trace },
             { .type = SYMBOL_FIND_EXPORT, .name = "_ZN7StarMap14GetNewLocationEv" },
             { 0 } }
};
FuncInfo FUNCINFO(StarMap_GetNewLocation) = {
    .nargs   = 1,
    .stdcall = true,
    .args    = { { 4, ARG_PTR, REG_ECX, false } },
    .rettype = RET_PTR
};

Symbol SYM(StarMap_GetWaitLocation) = {
    SYMNAME("StarMap::GetWaitLocation"),
    .find = { { .type = SYMBOL_FIND_DISASM, .disasm = &CommandGui_OnLoop_trace },
             { .type = SYMBOL_FIND_EXPORT, .name = "_ZN7StarMap15GetWaitLocationEv" },
             { 0 } }
};
FuncInfo FUNCINFO(StarMap_GetWaitLocation) = {
    .nargs   = 1,
    .stdcall = true,
    .args    = { { 4, ARG_PTR, REG_ECX, false } },
    .rettype = RET_PTR
};

DisasmTrace StarMap_GetNewLocation_trace = {
    .c    = DTRACE_ADDR,
    .csym = &SYM(StarMap_GetNewLocation),
    .ops  = { { DT_OP(SKIP), .imin = 8, .imax = 16 },
             { I_CALL, .argout = { DT_OUT_SYM1 } },   // CALL StarMap::UpdateDangerZone
              { DT_OP(SKIP), .imin = 5, .imax = 12 },
             { I_ADD,
                .argf   = { 0, ARG_ADDR },
                .args   = { { 0 }, { .addr = 1 } },
                .argout = { DT_OUT_SYM2 } },    // loc->visited++
              { DT_OP(FINISH) } },
    .out  = { &SYM(StarMap_UpdateDangerZone),   // DT_OUT_SYM1
              &SYM(Location_visited_offset) }
};

Symbol SYM(StarMap_UpdateDangerZone) = {
    SYMNAME("StarMap::UpdateDangerZone"),
    .find = { { .type = SYMBOL_FIND_DISASM, .disasm = &StarMap_GetNewLocation_trace },
             { .type = SYMBOL_FIND_EXPORT, .name = "_ZN7StarMap16UpdateDangerZoneEv" },
             { 0 } }
};
FuncInfo FUNCINFO(StarMap_UpdateDangerZone) = {
    .nargs   = 1,
    .stdcall = true,
    .args    = { { 4, ARG_PTR, REG_ECX, false } },
    .rettype = RET_VOID
};

DisasmTrace StarMap_UpdateDangerZone_trace = {
    .c    = DTRACE_ADDR,
    .csym = &SYM(StarMap_UpdateDangerZone),
    .ops  = { { DT_OP(SKIP), .imin = 10, .imax = 16 },
             { I_CMP,
                .argf   = { ARG_PTRSIZE, ARG_ADDR },
                .args   = { { .ptrsize = 1 }, { .addr = 0 } },
                .argout = { DT_OUT_SYM1 } },
             { DT_OP(FINISH) } },
    .out  = { &SYM(StarMap_waiting_running_offset) }
};

Symbol SYM(StarMap_waiting_running_offset) = {
    SYMNAME("StarMap->waiting.running"),
    .find = { { .type = SYMBOL_FIND_DISASM, .disasm = &StarMap_UpdateDangerZone_trace }, { 0 } }
};

DisasmTrace StarMap_NewGame_START_GAME_trace = {
    .c    = DTRACE_STRREFS,
    .cstr = "START_GAME",
    .ops  = { { I_MOV },
             { I_CALL },   // string("START_GAME")
              { DT_OP(SKIP), .imin = 0, .imax = 5 },
             { I_MOV,
                .argf = { ARG_REG, ARG_ADDR },
                .args = { { REG_ESP }, { .addr = 0xffffffff } } },   // seed = -1
              { DT_OP(SKIP), .imin = 1, .imax = 6 },
             { I_CALL, .argout = { DT_OUT_SYM1 } },                   // CALL GetBaseEvent
              { DT_OP(FINISH) } },
    .out  = { &SYM(EventGenerator_GetBaseEvent) }
};

DisasmTrace StarMap_TurnIntoFleetLocation_trace = {
    .c    = DTRACE_STRREFS,
    .cstr = "FLEET_EASY_BEACON",
    .mod  = DTRACE_MOD_FUNCSTART,
    .ops  = { { DT_OP(NOOP), .outip = DT_OUT_SYM1 },
             { DT_OP(SKIP), .imin = 6, .imax = 18 },
             { I_MOV,
                .argf = { ARG_PTRSIZE, ARG_ADDR },
                .args = { { .ptrsize = 1 }, { .addr = 1 } } },   // loc->dangerZone = true
              { DT_OP(SKIP), .imin = 0, .imax = 3 },
             { I_MOV,
                .argf = { ARG_PTRSIZE, ARG_ADDR },
                .args = { { .ptrsize = 1 }, { .addr = 0 } } },   // loc->fleetChanging = false
              { DT_OP(FINISH) } },
    .out  = { &SYM(StarMap_TurnIntoFleetLocation) }
};

Symbol SYM(StarMap_TurnIntoFleetLocation) = {
    SYMNAME("StarMap::TurnIntoFleetLocation"),
    .find = { { .type = SYMBOL_FIND_DISASM, .disasm = &StarMap_TurnIntoFleetLocation_trace },
             { .type = SYMBOL_FIND_EXPORT, .name = "_ZN7StarMap21TurnIntoFleetLocationEP8Location" },
             { 0 } }
};
FuncInfo FUNCINFO(StarMap_TurnIntoFleetLocation) = {
    .nargs   = 2,
    .stdcall = true,
    .args    = { { 4, ARG_PTR, REG_ECX, false }, { 4, ARG_PTR, 0, true } },
    .rettype = RET_VOID
};

// The only function that asks for an event with an unknown seed right at the start
DisasmTrace StarMap_AddQuest_trace = {
    .c    = DTRACE_CALLS,
    .csym = &SYM(EventGenerator_GetBaseEvent),
    .mod  = DTRACE_MOD_FUNCSTART,
    .ops  = { { DT_OP(NOOP), .outip = DT_OUT_SYM1 },
             { DT_OP(SKIP), .imin = 8, .imax = 18 },
             { I_MOV,
                .argf = { ARG_REG, ARG_ADDR },
                .args = { { REG_ESP }, { .addr = 0xffffffff } } },   // seed = -1
              { DT_OP(SKIP), .imin = 5, .imax = 12 },
             { I_CALL, .argf = { ARG_ADDR }, .argsym = { &SYM(EventGenerator_GetBaseEvent) } },
             { DT_OP(SKIP), .imin = 0, .imax = 2 },
             { I_TEST },    // if (event)
              { DT_OP(SKIP), .imin = 1, .imax = 4 },
             { I_MOV,       // locations.start
                .argf   = { 0, ARG_PTRSIZE },
                .args   = { { 0 }, { .ptrsize = 4 } },
                .argcap = { DT_CAPTURE1 },
                .argout = { 0, DT_OUT_SYM2 } },
             { DT_OP(SKIP), .imin = 4, .imax = 14 },
             { I_MOV,       // locations[i]; it tells the start from the end, loaded in any order
                .argf   = { 0, ARG_REG },
                .argcap = { 0, DT_MATCH1 } },
             { DT_OP(FINISH) } },
    .out  = { &SYM(StarMap_AddQuest), &SYM(StarMap_locations_offset) }
};

Symbol SYM(StarMap_AddQuest) = {
    SYMNAME("StarMap::AddQuest"),
    .find = { { .type = SYMBOL_FIND_DISASM, .disasm = &StarMap_AddQuest_trace },
             { .type = SYMBOL_FIND_EXPORT,
                .name =
                    "_ZN7StarMap8AddQuestENSt7__cxx1112basic_stringIcSt11char_traitsIcESaIcEEEb" },
             { 0 } }
};
FuncInfo FUNCINFO(StarMap_AddQuest) = {
    .nargs   = 3,
    .stdcall = true,
    .args    = { { 4, ARG_PTR, REG_ECX, false }, { 4, ARG_PTR, 0, true }, { 4, ARG_INT, 0, true } },
    .rettype = RET_VOID
};

Symbol SYM(StarMap_locations_offset) = {
    SYMNAME("StarMap->locations"),
    .find = { { .type = SYMBOL_FIND_DISASM, .disasm = &StarMap_AddQuest_trace }, { 0 } }
};

DisasmTrace StarMap_AdvanceWorldLevel_trace = {
    .c    = DTRACE_STRREFS,
    .cstr = "ACH_SECTOR_5",
    .mod  = DTRACE_MOD_FUNCSTART,
    .ops  = { { DT_OP(NOOP), .outip = DT_OUT_SYM1 },
             { DT_OP(SKIP), .imin = 0, .imax = 14 },
             { I_ADD, .argf = { 0, ARG_ADDR }, .args = { { 0 }, { .addr = 1 } } },   // worldLevel++
              { DT_OP(SKIP), .imin = 0, .imax = 2 },
             { I_CMP },   // if (worldLevel > 3)
              { DT_OP(FINISH) } },
    .out  = { &SYM(StarMap_AdvanceWorldLevel) }
};

Symbol SYM(StarMap_AdvanceWorldLevel) = {
    SYMNAME("StarMap::AdvanceWorldLevel"),
    .find = { { .type = SYMBOL_FIND_DISASM, .disasm = &StarMap_AdvanceWorldLevel_trace },
             { .type = SYMBOL_FIND_EXPORT, .name = "_ZN7StarMap17AdvanceWorldLevelEv" },
             { 0 } }
};
FuncInfo FUNCINFO(StarMap_AdvanceWorldLevel) = {
    .nargs   = 1,
    .stdcall = true,
    .args    = { { 4, ARG_PTR, REG_ECX, false } },
    .rettype = RET_VOID
};

DisasmTrace StarMap_GenerateMap_Clear_trace = {
    .c    = DTRACE_ADDR,
    .csym = &SYM(StarMap_GenerateMap),
    .ops  = { { DT_OP(SKIP), .imin = 40, .imax = 85 },
             { I_CALL },                                         // CALL StarMap::DeleteMap
              { I_MOV, .argf = { ARG_REG }, .args = { { REG_ECX } } },   // this = Generator
              { I_CALL, .argout = { DT_OUT_SYM1 } },              // CALL EventGenerator::Clear
              { DT_OP(FINISH) } },
    .out  = { &SYM(EventGenerator_Clear) }
};
