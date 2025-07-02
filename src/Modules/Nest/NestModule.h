#pragma once
#include "common.h"
#include "Modules/Module.h"

class NestModule : public Module
{
public:
	NestModule(const ModuleSection& moduleConfig, TransientConfig& transientConfig);

    virtual void AddSources(const SecretsReader& secretsConfig, std::vector<Source*>& sources) override;
};
