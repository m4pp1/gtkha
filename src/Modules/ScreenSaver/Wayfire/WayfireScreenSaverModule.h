#pragma once
#include "common.h"
#include "Modules/ScreenSaver/ScreenSaverModule.h"

class WayfireScreenSaverModule : public ScreenSaverModule
{
public:
	WayfireScreenSaverModule(const ModuleSection& moduleConfig, TransientConfig& transientConfig);
	~WayfireScreenSaverModule();

	virtual void InitMainWindow(GtkWindow* window) override;
	virtual bool IsActive() override;
	virtual void Activate() override;
};
