#include "logentspec.h"
#include "proto.h"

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

// The full price of an item from an event, sent after its InvAdd. It sells for half of that.
LogEntSpec Log_InvValue = {
    .id         = "InvValue",
    .numParams  = 3,
    .priority   = 17,
    .paramTypes = { LP_STRING, LP_STRING, LP_INT  },
    .paramNames = { "type",    "name",    "value" }
};

// Ship systems. The names are FTL's internal ones, capitalized, plus "Reactor" for upgrades.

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
