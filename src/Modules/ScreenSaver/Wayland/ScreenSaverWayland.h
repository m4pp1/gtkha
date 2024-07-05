#pragma once
#include "common.h"
#include "Modules/ScreenSaver/ScreenSaver.h"

class WaylandScreenSaverModule : public ScreenSaverModule
{
public:
    WaylandScreenSaverModule(const ConfigFile& config);
    ~WaylandScreenSaverModule();

    virtual void InitMainWindow(GtkWindow* window) override;
	virtual bool IsActive(unsigned long& idle) override;
	virtual void Activate() override;
};
