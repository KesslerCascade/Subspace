#pragma once

#include "ftl/ftl.h"
#include "ftl/struct.h"
#include "hook/function.h"

// The hangar, where a new game is set up

typedef void (*FUNCTYPE(ShipBuilder_OnRender))(ShipBuilder* self);
DECLFUNC(ShipBuilder_OnRender);

// The ship that is shown
DECLSYM(ShipBuilder_currentShip_offset);
#define ShipBuilder_currentShip(sb) MEMBER(ftlbase, ShipBuilder, sb, ShipManager*, currentShip)

// shipSelect.bOpen, whether the list of ships covers the hangar
DECLSYM(ShipBuilder_shipSelect_bOpen_offset);
#define ShipBuilder_shipSelect_bOpen(sb) MEMBER(ftlbase, ShipBuilder, sb, bool, shipSelect_bOpen)
