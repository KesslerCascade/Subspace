#pragma once

#include "run/logformat.h"

// The combat log in the database. New entries are rows of combatlog_current. Once the ship leaves the
// beacon, they are packed into a single row of combatlog, which takes about an eighth of the space.
//
// Its data is JSON, compressed by zlib, and the size is that of the JSON. The entries are taken apart
// into arrays, so that what is alike is close together:
//
//   kinds       the ids of the entries that there are
//   kind        for each entry, an index into kinds
//   time        milliseconds since the previous entry, for the first since the time in the row
//   gametime    the same, for the first since 0
//   fight       the number of the fight
//   params      for each id an array for each of its parameters, with the values in order

// Packs the entries of a run
// @param before Only those from before this savepoint, or -1 for all
void combatdbPack(Subspace* ss, int64 runid, int64 before);

// Packs what is left of all other runs, after a new one was started. Those that were given up have
// the entries of their last beacon left.
void combatdbPackOthers(Subspace* ss, int64 runid);

// Gets the numbers of the last entry and the last fight of a run, 0 if there are none
void combatdbLast(_Out_ int32* seq, _Out_ int32* fight, Subspace* ss, int64 runid);

// Copies the entries of a run from before a savepoint, and those at it up to a time, to a new one
bool combatdbCopy(Subspace* ss, int64 to, int64 from, int64 savepoint, int64 before);

typedef struct CombatReader CombatReader;

// Reads the entries of a run in order, whether they are packed or not
CombatReader* combatdbOpen(Subspace* ss, int64 runid);

// Gets the next entry. Its params belong to the reader, until the next call.
// @return false after the last one, or if there was an error
bool combatdbNext(CombatReader* rd, _Out_ LogRow* row);

// @return false if anything couldn't be read
bool combatdbClose(_Inout_ CombatReader** rd);
