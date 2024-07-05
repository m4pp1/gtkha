#pragma once
#include "common.h"
#include "Modules/Module.h"

class ScreenSaverModule : public Module
{
public:
    ScreenSaverModule(const ConfigFile& config) : Module(config) {}
	virtual ~ScreenSaverModule() {}

    virtual void InitMainWindow(GtkWindow* window);
    virtual void Tick();

	virtual bool IsActive(unsigned long& idle) = 0;
	virtual void Activate() = 0;

    virtual void PauseToggled() override;

private:
	bool mOldInScreenSaver = false;
	bool mCurInScreenSaver = false;

	bool mInScreenSaver = false;
};
