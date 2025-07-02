#pragma once
#include "common.h"
#include "Modules/Module.h"

class HueModule : public Module
{
public:
	HueModule(const ModuleSection& moduleConfig, TransientConfig& transientConfig, const SecretsReader& secretsConfig) : Module(moduleConfig, transientConfig, secretsConfig) {}

    virtual void AddSources(const SecretsReader& secretsConfig, std::vector<Source*>& sources) override;
};
