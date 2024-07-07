#pragma once
#include "common.h"
#include "Modules/Module.h"

class HueModule : public Module
{
public:
	HueModule(const ConfigFile& config) : Module(config) {}

    virtual void AddSources(const ConfigFile& secretsConfig, std::vector<Source*>& sources) override;
};
