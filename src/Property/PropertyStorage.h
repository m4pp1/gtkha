#pragma once
#include "common.h"

union PropertyStorage
{
    bool  mEnabled;
    int   mIntValue;
    float mFloatValue;
    char* mString = nullptr;
};
