#include "logentspec.h"
#include "proto.h"

#include <stddef.h>

LogEntSpec Log_Scrap = {
    .id         = "Scrap",
    .numParams  = 3,
    .priority   = 15, // Should come after events; since those often give scrap rewards
    .paramTypes = { LP_STRING, LP_INT,   LP_INT      },
    .paramNames = { "source",  "amount", "rawamount" }
};

LogEntSpec Log_HullDamage = {
    .id         = "HullDamage",
    .numParams  = 2,
    .paramTypes = { LP_STRING, LP_INT   },
    .paramNames = { "source",  "amount" }
};

// these end the run, so they are sent after anything else that happened
LogEntSpec Log_Victory = { .id = "Victory", .numParams = 0, .priority = 20 };
LogEntSpec Log_Defeat  = { .id         = "Defeat",
                           .numParams  = 1,
                           .priority   = 20,
                           .paramTypes = { LP_STRING },
                           .paramNames = { "reason" } };
LogEntSpec Log_Abandon = { .id         = "Abandon",
                           .numParams  = 1,
                           .paramTypes = { LP_STRING },
                           .paramNames = { "reason" } };

LogEntSpec Log_Jump = { .id = "Jump", .priority = 2, .numParams = 0 };
LogEntSpec Log_Wait = { .id = "Wait", .priority = 2, .numParams = 0 };

LogEntSpec Log_Event = {
    .id         = "Event",
    .numParams  = 3,
    .priority   = 10, // make sure this is sent AFTER LoadGame and such
    .paramTypes = { LP_STRING, LP_INT,    LP_INT  },
    .paramNames = { "name",    "initial", "visit" }
};

LogEntSpec Log_Ship = { .id         = "Ship",
                        .numParams  = 1,
                        .priority   = 11,   // should always be sent AFTER the Event
                        .paramTypes = { LP_STRING },
                        .paramNames = { "name" } };

// A ship other than the player's jumped away
LogEntSpec Log_Escape = { .id         = "Escape",
                          .numParams  = 1,
                          .priority   = 2,
                          .paramTypes = { LP_STRING },
                          .paramNames = { "name" } };

LogEntSpec Log_Sector = {
    .id         = "Sector",
    .numParams  = 2,
    .priority   = 1, // before Jump / Wait
    .paramTypes = { LP_STRING, LP_INT },
    .paramNames = { "type",    "seed" }
};

LogEntSpec Log_Start = {
    .id         = "Start",
    .numParams  = 4,
    .priority   = 0,
    .paramTypes = { LP_STRING, LP_STRING, LP_INT, LP_INT       },
    .paramNames = { "ship",    "name",    "seed", "difficulty" }
};

// Iventory tracking

const char* InventoryTypeNames[INVT_Count] = { NULL, "Weapon", "Drone", "Augment" };

const char* InventoryLocationNames[INVL_Count] = { NULL,     "Cargo",    "Weapons",
                                                   "Drones", "Augments", "Overflow" };

LogEntSpec Log_InvAdd = {
    .id         = "InvAdd",
    .numParams  = 4,
    .priority   = 16,
    .paramTypes = { LP_STRING, LP_STRING, LP_STRING, LP_STRING  },
    .paramNames = { "source",  "type",    "name",    "location" }
};

LogEntSpec Log_InvMove = {
    .id         = "InvMove",
    .numParams  = 4,
    .priority   = 5,
    .paramTypes = { LP_STRING, LP_STRING, LP_STRING, LP_STRING },
    .paramNames = { "type",    "name",    "from",    "to"      }
};

LogEntSpec Log_InvRemove = {
    .id         = "InvRemove",
    .numParams  = 4,
    .priority   = 14,
    .paramTypes = { LP_STRING, LP_STRING, LP_STRING, LP_STRING  },
    .paramNames = { "disp",    "type",    "name",    "location" }
};

LogEntSpec Log_Resource = {
    .id         = "Resource",
    .numParams  = 4,
    .priority   = 13,
    .paramTypes = { LP_STRING, LP_STRING, LP_INT,   LP_INT  },
    .paramNames = { "source",  "type",    "amount", "total" }
};

// The full price of an item from an event, sent after its InvAdd. It sells for half of that. Useslogged is
// set for a weapon or drone, and missing in older logs, which don't have InvUse.
LogEntSpec Log_InvValue = {
    .id         = "InvValue",
    .numParams  = 4,
    .priority   = 17,
    .paramTypes = { LP_STRING, LP_STRING, LP_INT,  LP_BOOL      },
    .paramNames = { "type",    "name",    "value", "useslogged" }
};

// A weapon was fired or a drone deployed for the first time, or for the first time since a saved game was
// loaded. If there are several of that name in the same place, number says which one it is, starting at 1 for
// the one that came first.
LogEntSpec Log_InvUse = {
    .id         = "InvUse",
    .numParams  = 4,
    .priority   = 18,
    .paramTypes = { LP_STRING, LP_STRING, LP_STRING,  LP_INT   },
    .paramNames = { "type",    "name",    "location", "number" }
};

// Ship systems. The names are FTL's internal ones, capitalized, plus "Reactor" for upgrades.
// The cost of an upgrade is 0 if an event gave it.

LogEntSpec Log_SystemAdd = {
    .id         = "SystemAdd",
    .numParams  = 2,
    .priority   = 16,
    .paramTypes = { LP_STRING, LP_STRING },
    .paramNames = { "source",  "name"    }
};

LogEntSpec Log_SystemRemove = {
    .id         = "SystemRemove",
    .numParams  = 2,
    .priority   = 14,
    .paramTypes = { LP_STRING, LP_STRING },
    .paramNames = { "source",  "name"    }
};

LogEntSpec Log_Upgrade = {
    .id         = "Upgrade",
    .numParams  = 4,
    .priority   = 16,
    .paramTypes = { LP_STRING, LP_INT, LP_INT, LP_INT },
    .paramNames = { "name",    "from", "to",   "cost" }
};

// Crew. The race is FTL's internal name for it. Two of the same race can have the same name, so number
// says which one it is, starting at 1 for the one that joined first.

LogEntSpec Log_CrewAdd = {
    .id         = "CrewAdd",
    .numParams  = 3,
    .priority   = 16,
    .paramTypes = { LP_STRING, LP_STRING, LP_STRING },
    .paramNames = { "source",  "race",    "name"    }
};

// Only those who are gone for good. The source is Dismissed if the player did it on the crew screen,
// Event if an event took them, or else Died.
LogEntSpec Log_CrewRemove = {
    .id         = "CrewRemove",
    .numParams  = 4,
    .priority   = 14,
    .paramTypes = { LP_STRING, LP_STRING, LP_STRING, LP_INT   },
    .paramNames = { "source",  "race",    "name",    "number" }
};

LogEntSpec Log_CrewRename = {
    .id         = "CrewRename",
    .numParams  = 4,
    .priority   = 15,
    .paramTypes = { LP_STRING, LP_STRING, LP_STRING, LP_INT   },
    .paramNames = { "race",    "from",    "to",      "number" }
};

// In older logs only, a crew member bought in a store
LogEntSpec Log_CrewHire = { .id         = "CrewHire",
                            .numParams  = 1,
                            .priority   = 16,
                            .paramTypes = { LP_STRING },
                            .paramNames = { "race" } };

// A store appeared at the beacon, either on arriving or later through an event
LogEntSpec Log_Store = { .id = "Store", .numParams = 0, .priority = 12 };

// Combat log. These are sent together, see game/combat/combat.h. The ship is the one that the entry is
// about: whose weapon it is, or who got hit. A shot has the same number in all entries about it; they
// start at 1 again at each beacon. Weapons, drones, systems and races have FTL's internal names. Rooms
// are numbered as FTL does, and -1 if it isn't in one.

// The name is the enemy ship's blueprint, and stage that of the flagship or 0. The hazards are Asteroids,
// Sun, Pulsar, Battery, Nebula and Storm, with commas between them. Resumed is set if the fight had
// already started: after loading a saved game, or when the log was turned on.
LogEntSpec Log_FightStart = {
    .id          = "FightStart",
    .combat      = true,
    .numParams   = 8,
    .paramTypes  = { LP_STRING, LP_INT, LP_INT,    LP_INT,      LP_INT,         LP_INT,  LP_STRING, LP_BOOL   },
    .paramNames  = { "name",    "hull", "maxhull", "enemyhull", "enemymaxhull", "stage", "hazard",  "resumed" }
};

// The result is Destroyed, CrewKilled, Escaped, PlayerJumped, Surrender or Defeat
LogEntSpec Log_FightEnd = {
    .id          = "FightEnd",
    .combat      = true,
    .numParams   = 3,
    .paramTypes  = { LP_STRING, LP_INT, LP_INT      },
    .paramNames  = { "result",  "hull", "enemyhull" }
};

// The source is Weapon, Artillery, Drone, Battery, Surge or Crystal. The slot counts from 1, or is 0 if it
// isn't in one.
LogEntSpec Log_Shoot = {
    .id          = "Shoot",
    .combat      = true,
    .numParams   = 5,
    .paramTypes  = { LP_SHIP, LP_INT, LP_STRING, LP_STRING, LP_INT },
    .paramNames  = { "ship",  "shot", "source",  "name",    "slot" }
};

// The result is Hit, Absorbed, Dodged, Missed, ShotDown or Collided. If another shot did it, that is by.
// The chance is the percentage that the ship it was fired at would not dodge it, at the moment when FTL
// rolled for that. It is -1 if FTL never did: it was shot down before, or can't be dodged, like a beam.
LogEntSpec Log_ShotEnd = {
    .id          = "ShotEnd",
    .combat      = true,
    .numParams   = 5,
    .paramTypes  = { LP_SHIP, LP_INT, LP_STRING, LP_INT, LP_INT   },
    .paramNames  = { "ship",  "shot", "result",  "by",   "chance" }
};

// Damage to a ship, as much as it really took. The shot is 0 for anything else that did it, and then the
// source says what.
LogEntSpec Log_Hit = {
    .id          = "Hit",
    .combat      = true,
    .numParams   = 8,
    .paramTypes  = { LP_SHIP, LP_INT, LP_STRING, LP_INT, LP_STRING, LP_INT, LP_INT,      LP_INT },
    .paramNames  = { "ship",  "shot", "source",  "room", "system",  "hull", "sysdamage", "ion"  }
};

// Damage to one of the crew by a shot. Here and below, crew is a number from a Crew entry.
LogEntSpec Log_CrewHit = {
    .id          = "CrewHit",
    .combat      = true,
    .hiddenEnemy = true,
    .numParams   = 5,
    .paramTypes  = { LP_SHIP, LP_INT, LP_INT, LP_INT, LP_INT   },
    .paramNames  = { "ship",  "shot", "crew", "room", "amount" }
};

LogEntSpec Log_Shields = {
    .id          = "Shields",
    .combat      = true,
    .numParams   = 4,
    .paramTypes  = { LP_SHIP, LP_INT,   LP_INT,      LP_INT  },
    .paramNames  = { "ship",  "layers", "maxlayers", "super" }
};

// Ion is how much of it is locked, or -1 if it is while in use, such as a cloak. A ship can have more than
// one of the same system, in different rooms: the artillery of the flagship.
LogEntSpec Log_System = {
    .id          = "System",
    .combat      = true,
    .numParams   = 6,
    .paramTypes  = { LP_SHIP, LP_STRING, LP_INT, LP_INT,   LP_INT,      LP_INT },
    .paramNames  = { "ship",  "system",  "room", "health", "maxhealth", "ion"  }
};

LogEntSpec Log_Power = {
    .id          = "Power",
    .combat      = true,
    .hiddenEnemy = true,
    .numParams   = 4,
    .paramTypes  = { LP_SHIP, LP_STRING, LP_INT, LP_INT  },
    .paramNames  = { "ship",  "system",  "room", "power" }
};

LogEntSpec Log_Cloak = {
    .id          = "Cloak",
    .combat      = true,
    .numParams   = 2,
    .paramTypes  = { LP_SHIP, LP_BOOL },
    .paramNames  = { "ship",  "on"    }
};

LogEntSpec Log_Battery = {
    .id          = "Battery",
    .combat      = true,
    .numParams   = 2,
    .paramTypes  = { LP_SHIP, LP_BOOL },
    .paramNames  = { "ship",  "on"    }
};

// The ship is the one that hacks. The state is Attached, Pulse, Ended (the pulse) or Detached.
LogEntSpec Log_Hack = {
    .id          = "Hack",
    .combat      = true,
    .numParams   = 4,
    .paramTypes  = { LP_SHIP, LP_STRING, LP_INT, LP_STRING },
    .paramNames  = { "ship",  "system",  "room", "state"   }
};

// The ship is the crew member's own
LogEntSpec Log_MindControl = {
    .id          = "MindControl",
    .combat      = true,
    .numParams   = 3,
    .paramTypes  = { LP_SHIP, LP_INT, LP_BOOL },
    .paramNames  = { "ship",  "crew", "on"    }
};

// The ship is the crew member's own
LogEntSpec Log_Teleport = {
    .id          = "Teleport",
    .combat      = true,
    .numParams   = 4,
    .paramTypes  = { LP_SHIP, LP_INT, LP_SHIP,  LP_INT },
    .paramNames  = { "ship",  "crew", "toship", "room" }
};

// The state is Deployed, Off or Destroyed
LogEntSpec Log_Drone = {
    .id          = "Drone",
    .combat      = true,
    .numParams   = 4,
    .paramTypes  = { LP_SHIP, LP_INT,  LP_STRING, LP_STRING },
    .paramNames  = { "ship",  "drone", "name",    "state"   }
};

LogEntSpec Log_RoomFire = {
    .id          = "RoomFire",
    .combat      = true,
    .hiddenEnemy = true,
    .numParams   = 3,
    .paramTypes  = { LP_SHIP, LP_INT, LP_BOOL },
    .paramNames  = { "ship",  "room", "on"    }
};

LogEntSpec Log_Breach = {
    .id          = "Breach",
    .combat      = true,
    .hiddenEnemy = true,
    .numParams   = 3,
    .paramTypes  = { LP_SHIP, LP_INT, LP_BOOL },
    .paramNames  = { "ship",  "room", "on"    }
};

// Sent once for everyone, when first seen
LogEntSpec Log_Crew = {
    .id          = "Crew",
    .combat      = true,
    .hiddenEnemy = true,
    .numParams   = 4,
    .paramTypes  = { LP_SHIP, LP_INT, LP_STRING, LP_STRING },
    .paramNames  = { "ship",  "crew", "name",    "race"    }
};

// The cause is Start (of the fight), Shot, Fire, Air, Fight, Heal, Clone or Other
LogEntSpec Log_CrewHealth = {
    .id          = "CrewHealth",
    .combat      = true,
    .hiddenEnemy = true,
    .numParams   = 4,
    .paramTypes  = { LP_SHIP, LP_INT, LP_INT,   LP_STRING },
    .paramNames  = { "ship",  "crew", "health", "cause"   }
};

LogEntSpec Log_CrewDeath = {
    .id          = "CrewDeath",
    .combat      = true,
    .hiddenEnemy = true,
    .numParams   = 4,
    .paramTypes  = { LP_SHIP, LP_INT, LP_INT, LP_STRING },
    .paramNames  = { "ship",  "crew", "room", "cause"   }
};
