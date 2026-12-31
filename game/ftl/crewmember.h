#pragma once

#include "ftl/ftl.h"
#include "ftl/struct.h"
#include "hook/function.h"

// CrewMember

// right after the vtable in all versions
#define CrewMember_iShipId(crew) (MEMBER_FIXED(ftlbase, CrewMember, crew, int, sizeof(void*)))

// dead crew stay dead unless clone_ready is set; then the clone bay is bringing them back
DECLSYM(CrewMember_bDead_offset);
#define CrewMember_bDead(crew) (MEMBER(ftlbase, CrewMember, crew, bool, bDead))
DECLSYM(CrewMember_clone_ready_offset);
#define CrewMember_clone_ready(crew) (MEMBER(ftlbase, CrewMember, crew, bool, clone_ready))

// the internal name of the race, such as "human"
DECLSYM(CrewMember_species_offset);
#define CrewMember_species(crew) (&MEMBER(ftlbase, CrewMember, crew, basic_string, species))
DECLSYM(CrewMember_crewNameLong_offset);
#define CrewMember_crewNameLong(crew) (&MEMBER(ftlbase, CrewMember, crew, TextString, crewNameLong))

DECLSYM(CrewMember_CountForVictory);
DECLSYM(CrewMember_vtable_CountForVictory_offset);

// drones that move around in a ship are derived from CrewMember, and never count for victory
#define CrewMember_isDrone(crew)                                                     \
    (*(addr_t*)(*(addr_t*)(crew) +                                                   \
                symAddr(ftlbase, CrewMember_vtable_CountForVictory_offset)) !=       \
     symAddr(ftlbase, CrewMember_CountForVictory))

DECLSYM(CrewMember_GetLongName);
DECLSYM(CrewMember_GetSpecies);
DECLSYM(CrewMember_Kill);

DECLSYM(CrewMember_CanHeal);
DECLSYM(CrewMember_health_offset);
#define CrewMember_health(crew) (MEMBER(ftlbase, CrewMember, crew, float, health))
DECLSYM(CrewMember_bSuffocating_offset);
#define CrewMember_bSuffocating(crew) (MEMBER(ftlbase, CrewMember, crew, bool, bSuffocating))
DECLSYM(CrewMember_iOnFire_offset);
#define CrewMember_iOnFire(crew) (MEMBER(ftlbase, CrewMember, crew, int, iOnFire))
DECLSYM(CrewMember_bFighting_offset);
#define CrewMember_bFighting(crew) (MEMBER(ftlbase, CrewMember, crew, bool, bFighting))

DECLSYM(CrewMember_InsideRoom);
DECLSYM(CrewMember_iRoomId_offset);
#define CrewMember_iRoomId(crew) (MEMBER(ftlbase, CrewMember, crew, int, iRoomId))

DECLSYM(CrewMember_GetControllable);
DECLSYM(CrewMember_bMindControlled_offset);
#define CrewMember_bMindControlled(crew) (MEMBER(ftlbase, CrewMember, crew, bool, bMindControlled))

// the ship they are on; iShipId is the one they belong to
DECLSYM(CrewMember_SetCurrentShip);
DECLSYM(CrewMember_currentShipId_offset);
#define CrewMember_currentShipId(crew) (MEMBER(ftlbase, CrewMember, crew, int, currentShipId))

// CrewMemberFactory

DECLSYM(CrewMemberFactory_Factory);
#define CrewFactory ((CrewMemberFactory*)symAddr(ftlbase, CrewMemberFactory_Factory))
DECLSYM(CrewMemberFactory_OnLoop);
DECLSYM(CrewMemberFactory_RemoveExcessCrew);

// vector<CrewMember*>: everyone on either ship, drones too, in the order they appeared
DECLSYM(CrewMemberFactory_crewMembers_offset);
#define CrewMemberFactory_crewMembers(factory) \
    (&MEMBER(ftlbase, CrewMemberFactory, factory, vector, crewMembers))

// CrewEquipBox: a crew member on the crew screen

typedef void (*FUNCTYPE(CrewEquipBox_RemoveItem))(CrewEquipBox* self);
DECLFUNC(CrewEquipBox_RemoveItem);
