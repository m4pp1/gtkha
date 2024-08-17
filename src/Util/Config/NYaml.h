#pragma once
#include "common.h"

#include "Util/Config/HNode.h"

// not (quite) yaml
// - concensus seems to be that yaml requires quite a complicated parser and tbh all the available implementations seem large
// - i don't need most yaml features (just strings is fine, meh to arrays), but i quite like it's general look
// - so let's make a cutdown version
const HNode* LoadNYaml(const char* filename);
