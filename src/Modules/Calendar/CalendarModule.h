#pragma once
#include "common.h"
#include "Modules/Module.h"

class CalendarModule : public Module
{
public:
	static void InitSecrets(const SecretsReader& secretsReader);

	CalendarModule(const ModuleSection& moduleConfig, TransientConfig& transientConfig);

    virtual void AddSources(const SecretsReader& secretsConfig, std::vector<Source*>& sources) override;
};
