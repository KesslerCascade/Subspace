#include "ftl/crewmember.h"
#include "hook/module.h"

// Where the function is in the virtual table, which starts with two other words
static void findCountForVictoryOffset(addr_t base, Symbol* sym, SymbolFind* find)
{
    ModuleInfo* mi = moduleInfo(base);
    addr_t func    = symAddr(base, CrewMember_CountForVictory);
    addr_t table   = getExport(base, "_ZTV10CrewMember");
    if (!func || !table)
        return;

    table += 2 * sizeof(addr_t);
    uintptr val;
    for (addr_t offset = 0; htFind(mi->relochash, uintptr, table + offset, uintptr, &val);
         offset += sizeof(addr_t)) {
        if (val == func) {
            sym->addr     = offset;
            sym->resolved = true;
            return;
        }
    }
}

Symbol SYM(CrewMember_CountForVictory) = {
    SYMNAME("CrewMember::CountForVictory"),
    .find = { { .type = SYMBOL_FIND_EXPORT, .name = "_ZN10CrewMember15CountForVictoryEv" }, { 0 } }
};

Symbol SYM(CrewMember_bDead_offset) = {
    SYMNAME("CrewMember->bDead"),
    .find = { { .type = SYMBOL_FIND_MEMBER, .cls = "CrewMember", .name = "bDead" }, { 0 } }
};

Symbol SYM(CrewMember_clone_ready_offset) = {
    SYMNAME("CrewMember->clone_ready"),
    .find = { { .type = SYMBOL_FIND_MEMBER, .cls = "CrewMember", .name = "clone_ready" }, { 0 } }
};

Symbol SYM(CrewMember_vtable_CountForVictory_offset) = {
    SYMNAME("CrewMember->CountForVictory"),
    .find = { { .type = SYMBOL_FIND_CUSTOM, .func = findCountForVictoryOffset }, { 0 } }
};

Symbol SYM(CrewMember_species_offset) = {
    SYMNAME("CrewMember->species"),
    .find = { { .type = SYMBOL_FIND_MEMBER, .cls = "CrewMember", .name = "species" }, { 0 } }
};

Symbol SYM(CrewMember_crewNameLong_offset) = {
    SYMNAME("CrewMember->crewNameLong"),
    .find = { { .type = SYMBOL_FIND_MEMBER, .cls = "CrewMember", .name = "blueprint.crewNameLong" }, { 0 } }
};

Symbol SYM(CrewMemberFactory_crewMembers_offset) = {
    SYMNAME("CrewMemberFactory->crewMembers"),
    .find = { { .type = SYMBOL_FIND_MEMBER,
                .cls = "CrewMemberFactory",
                .name = "crewMembers" },
             { 0 } }
};

Symbol SYM(CrewEquipBox_RemoveItem) = {
    SYMNAME("CrewEquipBox::RemoveItem"),
    .find = { { .type = SYMBOL_FIND_EXPORT, .name = "_ZN12CrewEquipBox10RemoveItemEv" }, { 0 } }
};
FuncInfo FUNCINFO(CrewEquipBox_RemoveItem) = { .rettype = RET_VOID, .args = { ARG_PTR } };

Symbol SYM(CrewMemberFactory_Factory) = {
    SYMNAME("CrewMemberFactory::Factory"),
    .find = { { .type = SYMBOL_FIND_EXPORT, .name = "_ZN17CrewMemberFactory7FactoryE" }, { 0 } }
};

Symbol SYM(CrewMember_health_offset) = {
    SYMNAME("CrewMember->health"),
    .find = { { .type = SYMBOL_FIND_MEMBER, .cls = "CrewMember", .name = "health" }, { 0 } }
};

Symbol SYM(CrewMember_bSuffocating_offset) = {
    SYMNAME("CrewMember->bSuffocating"),
    .find = { { .type = SYMBOL_FIND_MEMBER, .cls = "CrewMember", .name = "bSuffocating" }, { 0 } }
};

Symbol SYM(CrewMember_iOnFire_offset) = {
    SYMNAME("CrewMember->iOnFire"),
    .find = { { .type = SYMBOL_FIND_MEMBER, .cls = "CrewMember", .name = "iOnFire" }, { 0 } }
};

Symbol SYM(CrewMember_bFighting_offset) = {
    SYMNAME("CrewMember->bFighting"),
    .find = { { .type = SYMBOL_FIND_MEMBER, .cls = "CrewMember", .name = "bFighting" }, { 0 } }
};

Symbol SYM(CrewMember_iRoomId_offset) = {
    SYMNAME("CrewMember->iRoomId"),
    .find = { { .type = SYMBOL_FIND_MEMBER, .cls = "CrewMember", .name = "iRoomId" }, { 0 } }
};

Symbol SYM(CrewMember_bMindControlled_offset) = {
    SYMNAME("CrewMember->bMindControlled"),
    .find = { { .type = SYMBOL_FIND_MEMBER,
                .cls = "CrewMember",
                .name = "bMindControlled" },
             { 0 } }
};

Symbol SYM(CrewMember_currentShipId_offset) = {
    SYMNAME("CrewMember->currentShipId"),
    .find = { { .type = SYMBOL_FIND_MEMBER, .cls = "CrewMember", .name = "currentShipId" }, { 0 } }
};
