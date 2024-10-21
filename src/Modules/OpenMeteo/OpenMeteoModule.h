#pragma once
#include "common.h"
#include "Modules/Module.h"

class OpenMeteoModule : public Module
{
public:
	OpenMeteoModule(const ModuleSection& moduleConfig, TransientConfig& transientConfig);
	~OpenMeteoModule();

    virtual void AddSources(const SecretsReader& secretsConfig, std::vector<Source*>& sources) override;
};
