#pragma once
#include "common.h"
#include "Modules/ScreenSaver/ScreenSaverModule.h"

class X11ScreenSaverModule : public ScreenSaverModule
{
public:
	X11ScreenSaverModule(const ModuleSection& moduleConfig, TransientConfig& transientConfig, const SecretsReader& secretsConfig);

	virtual void InitMainWindow(const InitMainWindowState& initMainWindowState) override;
	virtual bool IsBlanked() override;
	virtual void ForceBlank() override;
};
