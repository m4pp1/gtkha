#pragma once
#include "common.h"
#include "Modules/ScreenSaver/ScreenSaverModule.h"

class X11ScreenSaverModule : public ScreenSaverModule
{
public:
    X11ScreenSaverModule(const ModulesReader& config);

    virtual void InitMainWindow(GtkWindow* window) override;
	virtual bool IsActive() override;
	virtual void Activate() override;
};
