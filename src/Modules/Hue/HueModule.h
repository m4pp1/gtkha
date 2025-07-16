#pragma once
#include "common.h"
#include "Modules/Module.h"

class HueModule : public Module
{
public:
	HueModule(const InitParams& initParams) : Module(initParams) {}

    virtual void AddSources(const SecretsReader& secretsConfig, std::vector<Source*>& sources) override;
};
