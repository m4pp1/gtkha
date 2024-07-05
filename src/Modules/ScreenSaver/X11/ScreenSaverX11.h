#pragma once
#include "common.h"
#include "Modules/ScreenSaver/ScreenSaver.h"

class X11ScreenSaverModule : public ScreenSaverModule
{
public:
    X11ScreenSaverModule(const ConfigFile& config);

	virtual bool IsActive(unsigned long& idle) override;
	virtual void Activate() override;
};
