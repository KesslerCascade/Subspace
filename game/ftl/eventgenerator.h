#pragma once

#include "ftl/ftl.h"
#include "ftl/struct.h"
#include "hook/function.h"

extern DisasmTrace EventGenerator_GetBaseEvent_trace;
extern DisasmTrace EventGenerator_Clear_trace;

// FTL functions & wrappers below

// The event is made with this seed, or from where the generator is if it is -1
typedef LocationEvent* (*FUNCTYPE(EventGenerator_GetBaseEvent))(EventGenerator* self,
                                                                basic_string* name, int worldLevel,
                                                                bool isUnique, int seed);
DECLFUNC(EventGenerator_GetBaseEvent);

// Puts back all events and texts that were used, for a new sector
typedef void (*FUNCTYPE(EventGenerator_Clear))(EventGenerator* self);
DECLFUNC(EventGenerator_Clear);

// The trace makes sure of its size
typedef struct EventText {
    TextString text;
    basic_string planet;
    basic_string back;
} EventText;

typedef struct EventTextNode {
    struct EventTextNode* next;
    basic_string name;
    vector texts;   // vector<EventText>
} EventTextNode;

// unordered_map<string, vector<EventText>>
DECLSYM(EventGenerator_textLists_offset);
#define EventGenerator_textLists(gen) (&MEMBER(ftlbase, EventGenerator, gen, hash_map, textLists))
