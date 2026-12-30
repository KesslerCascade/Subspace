#include "ftl/location.h"

Symbol SYM(Location_event_offset) = {
    SYMNAME("Location->event"),
    .find = { { .type = SYMBOL_FIND_MEMBER, .cls = "Location", .name = "event" }, { 0 } }
};

Symbol SYM(Location_visited_offset) = {
    SYMNAME("Location->visited"),
    .find = { { .type = SYMBOL_FIND_MEMBER, .cls = "Location", .name = "visited" }, { 0 } }
};

Symbol SYM(LocationEvent_eventName_offset) = {
    SYMNAME("LocationEvent->eventName"),
    .find = { { .type = SYMBOL_FIND_MEMBER, .cls = "LocationEvent", .name = "eventName" }, { 0 } }
};
