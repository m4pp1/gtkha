#pragma once
#include "common.h"
#include "Modules/ScreenSaver/ScreenSaverModule.h"

class X11ScreenSaverModule : public ScreenSaverModule
{
public:
    X11ScreenSaverModule(const ConfigFile& config);

	virtual bool IsActive() override;
	virtual void Activate() override;
};
