#pragma once
#include "common.h"
#include "Modules/Module.h"

class ScreenSaverModule : public Module
{
public:
    ScreenSaverModule(const ConfigFile& config) : Module(config) {}
	virtual ~ScreenSaverModule() {}

    // virtual void InitMainWindow(GtkWindow* window) {}

	virtual bool IsActive(unsigned long& idle) = 0;
	virtual void Activate() = 0;
};
