#pragma once
#include "ftl/ftl.h"
#include "ftl/struct.h"
#include "hook/function.h"

// FTL functions & wrappers below

DECLSYM(ShipBlueprint_blueprintName_offset);
#define ShipBlueprint_blueprintName(bprint) \
    (&MEMBER(ftlbase, ShipBlueprint, bprint, basic_string, blueprintName))

DECLSYM(ShipBlueprint_name_offset);
#define ShipBlueprint_name(bprint) (&MEMBER(ftlbase, ShipBlueprint, bprint, TextString, name))

DECLSYM(BlueprintManager_Blueprints);
#define Blueprints ((BlueprintManager*)symAddr(ftlbase, BlueprintManager_Blueprints))

typedef ShipBlueprint* (*FUNCTYPE(BlueprintManager_GetShipBlueprint))(BlueprintManager* self,
                                                                      basic_string* name,
                                                                      int sector);
DECLFUNC(BlueprintManager_GetShipBlueprint);

typedef AugmentBlueprint* (*FUNCTYPE(BlueprintManager_GetAugmentBlueprint))(BlueprintManager* self,
                                                                            basic_string* name);
DECLFUNC(BlueprintManager_GetAugmentBlueprint);
#define BlueprintManager_GetAugmentBlueprint(self, name) \
    FCALL(ftlbase, BlueprintManager_GetAugmentBlueprint, self, name)

DECLSYM(WeaponBlueprint_missiles_offset);
#define WeaponBlueprint_missiles(bprint) MEMBER(ftlbase, WeaponBlueprint, bprint, int, missiles)

DECLSYM(WeaponBlueprint_chargeLevels_offset);
#define WeaponBlueprint_chargeLevels(bprint) \
    MEMBER(ftlbase, WeaponBlueprint, bprint, int, chargeLevels)

DECLSYM(Blueprint_cost_offset);
#define Blueprint_cost(bprint) MEMBER(ftlbase, Blueprint, bprint, int, cost)

// right after the vtable in all versions
#define Blueprint_name(bprint) (&MEMBER_FIXED(ftlbase, Blueprint, bprint, basic_string, sizeof(void*)))

// Returns out
typedef basic_string* (*FUNCTYPE(BlueprintManager_GetUnusedCrewName))(basic_string* out,
                                                                      BlueprintManager* self,
                                                                      bool* isMale);
DECLFUNC(BlueprintManager_GetUnusedCrewName);
