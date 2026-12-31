#pragma once

#include "ftl/ftl.h"
#include "ftl/struct.h"
#include "hook/function.h"

extern DisasmTrace StoreBox_Purchase_trace;
extern DisasmTrace StoreBox_Purchase_sound_trace;
extern DisasmTrace StoreBox_Purchase_sound_trace_2;

// FTL functions & wrappers below

typedef void (*FUNCTYPE(StoreBox_Purchase))(StoreBox* self);
DECLFUNC(StoreBox_Purchase);

typedef void (*FUNCTYPE(AugmentStoreBox_Purchase))(AugmentStoreBox* self);
DECLFUNC(AugmentStoreBox_Purchase);

typedef void (*FUNCTYPE(CrewStoreBox_Purchase))(CrewStoreBox* self);
DECLFUNC(CrewStoreBox_Purchase);

DECLSYM(CrewStoreBox_blueprint_offset);
#define CrewStoreBox_blueprint(box) \
    ((Blueprint*)&MEMBER(ftlbase, CrewStoreBox, box, char, blueprint))

typedef void (*FUNCTYPE(DroneStoreBox_Purchase))(DroneStoreBox* self);
DECLFUNC(DroneStoreBox_Purchase);

typedef void (*FUNCTYPE(ItemStoreBox_Purchase))(ItemStoreBox* self);
DECLFUNC(ItemStoreBox_Purchase);

typedef void (*FUNCTYPE(RepairStoreBox_Purchase))(RepairStoreBox* self);
DECLFUNC(RepairStoreBox_Purchase);

typedef void (*FUNCTYPE(SystemStoreBox_Confirm))(SystemStoreBox* self, bool val);
DECLFUNC(SystemStoreBox_Confirm);

typedef void (*FUNCTYPE(SystemStoreBox_Purchase))(SystemStoreBox* self);
DECLFUNC(SystemStoreBox_Purchase);

typedef void (*FUNCTYPE(WeaponStoreBox_Purchase))(WeaponStoreBox* self);
DECLFUNC(WeaponStoreBox_Purchase);

// Fills one section of the store; type says what it sells
typedef void (*FUNCTYPE(Store_CreateStoreBoxes))(Store* self, int type, Equipment* equip);
DECLFUNC(Store_CreateStoreBoxes);

// Chooses what the sections of a new store sell, and fills them
typedef void (*FUNCTYPE(Store_OnInit))(Store* self, ShipManager* ship, Equipment* equip,
                                       int sectorLevel);
DECLFUNC(Store_OnInit);

#define STORE_SECTIONS     4
#define STORE_SECTION_NONE 7

// int[STORE_SECTIONS]
DECLSYM(Store_types_offset);
#define Store_types(store) (&MEMBER(ftlbase, Store, store, int, types))
