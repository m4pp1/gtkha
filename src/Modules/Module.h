#pragma once
#include "common.h"

class ConfigFile;

class Module
{
public:
    Module(const ConfigFile& config) {}
    virtual ~Module() {}

    virtual void Tick() {}
};
