#pragma once
#include "common.h"
#include "Modules/Module.h"

class AlsaModule : public Module
{
public:
	AlsaModule(const InitParams& initParams) : Module(initParams) {}

    virtual void AddSources(const SecretsReader& secretsConfig, std::vector<Source*>& sources) override;
};
