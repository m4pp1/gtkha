#pragma once
#include "common.h"
#include "Modules/ScreenSaver/ScreenSaverModule.h"

class WaylandScreenSaverModule : public ScreenSaverModule
{
public:
    WaylandScreenSaverModule(const ModuleSection& moduleConfig, TransientConfig& transientConfig);
    ~WaylandScreenSaverModule();

    virtual void InitMainWindow(GtkWindow* window) override;
	virtual bool IsActive() override;
	virtual void Activate() override;
};
