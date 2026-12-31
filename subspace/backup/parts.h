#pragma once

#include <cx/ssdtree.h>
#include <cx/string.h>

// The counters that a state or a run has for every computer that had a part in it: a tree with a number for
// each installation. See syncrule.h for what they tell.

SSDNode* partsCreate(void);
// Raises them to those in a tree
void partsMerge(SSDNode* parts, _In_opt_ SSDNode* tree, _In_opt_ strref path);
void partsRaise(SSDNode* parts, strref install, int64 counter);
// Whether something with these counters has all that is in the other
bool partsCovers(SSDNode* parts, SSDNode* other);
void partsStore(SSDNode* tree, strref path, SSDNode* parts);
int32 partsCount(SSDNode* parts);
int64 partsSum(SSDNode* parts);
