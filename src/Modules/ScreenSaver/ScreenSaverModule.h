#pragma once
#include "common.h"
#include "Modules/Module.h"

class ScreenSaverModule : public Module
{
public:
    ScreenSaverModule(const ModuleSection& moduleConfig, TransientConfig& transientConfig);
	virtual ~ScreenSaverModule() {}

    virtual void InitMainWindow(GtkWindow* window);
    virtual void Tick();

	virtual bool IsActive() = 0;
	virtual void Activate() = 0;

    virtual void PauseToggled() override;

private:
	bool mOldInScreenSaver = false;
	bool mCurInScreenSaver = false;

	bool mInScreenSaver = false;
};
