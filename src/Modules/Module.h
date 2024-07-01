#pragma once
#include "common.h"

class ConfigFile;
class Source;

class Module
{
public:
    Module(const ConfigFile& config) {}
    virtual ~Module() {}

    virtual void AddSources(const ConfigFile& config, std::vector<Source*>& sources) {}
    virtual void Tick() {}
};
