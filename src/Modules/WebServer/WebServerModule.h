#pragma once
#include "common.h"
#include "Modules/Module.h"

class WebHook
{
public:
	WebHook() {}

	virtual std::string Inject() const = 0;

	virtual bool Respond(const char* url) { return false; }
};

class WebServerModule : public Module
{
public:
	WebServerModule(const InitParams& initParams);
	virtual ~WebServerModule();

	virtual void InitMainWindow(const InitMainWindowState& initMainWindowState) override;
	virtual void Main_Tick(float dt) override;

	void RegisterHook(WebHook* hook);
	void UnregisterHook(WebHook* hook);

private:
	class WebListenServer* mListen;
	std::vector<WebHook*> mHooks;
};
