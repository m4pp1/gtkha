#pragma once
#include "common.h"
#include "Modules/Module.h"

class WebServerModule : public Module
{
public:
	WebServerModule(const InitParams& initParams);
	virtual ~WebServerModule();

	virtual void InitMainWindow(const InitMainWindowState& initMainWindowState) override;
	virtual void Main_Tick() override;

private:
	class WebListenServer* mListen;
};
