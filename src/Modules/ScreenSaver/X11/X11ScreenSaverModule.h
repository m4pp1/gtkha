#pragma once
#include "common.h"
#include "Modules/ScreenSaver/ScreenSaverModule.h"

class X11ScreenSaverModule : public ScreenSaverModule
{
public:
	X11ScreenSaverModule(const ModuleSection& moduleConfig, TransientConfig& transientConfig);

	virtual void InitMainWindow(GtkWindow* window) override;
	virtual bool IsBlanked() override;
	virtual void ForceBlank() override;
};
