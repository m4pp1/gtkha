#pragma once
#include "common.h"
#include <atomic>

// https://gpfault.net/posts/mapping-types-to-values.txt.html

extern std::atomic_int TypeIdCounter;

template<typename T>
int getTypeID()
{
    static int id = ++TypeIdCounter;
    return id;
}
