#pragma once
#include "common.h"
#include "Modules/Module.h"

class AlsaModule : public Module
{
public:
	AlsaModule(const ModuleSection& moduleConfig, TransientConfig& transientConfig, const SecretsReader& secretsConfig) : Module(moduleConfig, transientConfig, secretsConfig) {}

    virtual void AddSources(const SecretsReader& secretsConfig, std::vector<Source*>& sources) override;
};
