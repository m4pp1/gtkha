#pragma once
#include "common.h"
#include "Modules/ScreenSaver/ScreenSaverModule.h"

class WayfireScreenSaverModule : public ScreenSaverModule
{
public:
	WayfireScreenSaverModule(const ModuleSection& moduleConfig, TransientConfig& transientConfig, const SecretsReader& secretsConfig);
	~WayfireScreenSaverModule();

	virtual void InitMainWindow(const InitMainWindowState& initMainWindowState) override;
	virtual bool IsBlanked() override;
	virtual void ForceBlank() override;
};
