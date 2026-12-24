#pragma once

#include "ftl/ftl.h"
#include "ftl/struct.h"
#include "hook/function.h"

// The upgrade screen takes the scrap on every click, but only counts the upgrades. They are applied
// when it closes, or by ConfirmUpgrades if the game is saved while it is open.

extern DisasmTrace Upgrades_Close_trace;

typedef void (*FUNCTYPE(Upgrades_Close))(Upgrades* self);
DECLFUNC(Upgrades_Close);

typedef void (*FUNCTYPE(Upgrades_ConfirmUpgrades))(Upgrades* self);
DECLFUNC(Upgrades_ConfirmUpgrades);

DECLSYM(Upgrades_bOpen_offset);
#define Upgrades_bOpen(up) MEMBER(ftlbase, Upgrades, up, bool, bOpen)

// vector<UpgradeBox*>
DECLSYM(Upgrades_vUpgradeBoxes_offset);
#define Upgrades_vUpgradeBoxes(up) (&MEMBER(ftlbase, Upgrades, up, vector, vUpgradeBoxes))

// reactorButton.tempUpgrade
DECLSYM(Upgrades_reactorUpgrade_offset);
#define Upgrades_reactorUpgrade(up) MEMBER(ftlbase, Upgrades, up, int, reactorUpgrade)

DECLSYM(UpgradeBox_system_offset);
#define UpgradeBox_system(box) MEMBER(ftlbase, UpgradeBox, box, ShipSystem*, system)

DECLSYM(UpgradeBox_blueprint_offset);
#define UpgradeBox_blueprint(box) MEMBER(ftlbase, UpgradeBox, box, SystemBlueprint*, blueprint)

DECLSYM(UpgradeBox_tempUpgrade_offset);
#define UpgradeBox_tempUpgrade(box) MEMBER(ftlbase, UpgradeBox, box, int, tempUpgrade)

// vector<int>, the first is the cost of going from level 1 to 2
DECLSYM(SystemBlueprint_upgradeCosts_offset);
#define SystemBlueprint_upgradeCosts(bprint) \
    (&MEMBER(ftlbase, SystemBlueprint, bprint, vector, upgradeCosts))
