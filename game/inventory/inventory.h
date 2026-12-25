#pragma once

#include <cx/container/sarray.h>
#include "ftl/ftl.h"
#include "proto.h"

typedef struct InvItem {
    string name;
    InventoryType typ;
    InventoryLocation loc;

    Blueprint* bprint;   // only set while scanning, and not for installed augments
    bool ignore;       // for scanning purposes
} InvItem;
saDeclare(InvItem);

stDeclare(InvItem);
#define SType_InvItem                         InvItem*
#define STStorageType_InvItem                 InvItem
#define STypeArg_InvItem(type, val)           stgeneric(opaque, &(val))
#define STypeArgPtr_InvItem(type, val)        &stgeneric(opaque, val)
#define STypeCheckedArg_InvItem(type, val)    stType(type), stArg(type, val)
#define STypeCheckedPtrArg_InvItem(type, val) stType(type), stArgPtr(type, val)

int invCount(InventoryType typ, strref name, InventoryLocation where);
bool invMove(InventoryType typ, strref name, InventoryLocation from, InventoryLocation to);
void invAdd(InventoryType typ, strref name, InventoryLocation where);
bool invRemove(InventoryType typ, strref name, InventoryLocation where);
InventoryLocation invFindAndIgnore(InventoryType typ, strref name, InventoryLocation where);
void invRemoveAll(void);
void invClearIgnore(void);
void invReset(void);

void invScan(void);