#pragma once
#include "common.h"
#include "Modules/Module.h"

class HueModule : public Module
{
public:
	HueModule(const ModuleSection& moduleConfig, TransientConfig& transientConfig) : Module(moduleConfig, transientConfig) {}

    virtual void AddSources(const SecretsReader& secretsConfig, std::vector<Source*>& sources) override;
};
