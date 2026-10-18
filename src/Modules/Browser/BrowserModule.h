#pragma once
#include "common.h"
#include "Modules/Module.h"
#include "Modules/WebServer/WebServerModule.h"
#include "Layout/Node/Container/StackContainerLayoutNode.h"
#include "Util/Exec.h"

class BrowserModule : public Module, WebHook
{
public:
	BrowserModule(const InitParams& initParams);
	~BrowserModule();

	virtual bool CreateUINode(const HNode* hNode, LayoutNode* parentLayoutNode, const LayoutNodeInitData& init, const bool bTest, UILayoutNode** outNode) override;

	virtual void InitMainWindow(const InitMainWindowState& initMainWindowState) override;

	// WebHook
	virtual std::string Inject() const override;
	virtual bool Respond(const char* url) override;

protected:
	virtual void Bang_LoadURL(const char* args) = 0;
	virtual void Bang_Unload() = 0;
	virtual UILayoutNode* CreateBrowserNode(const HNode* hNode, LayoutNode* parentLayoutNode, const LayoutNodeInitData& init) = 0;

private:
	static int Static_Bang_LoadURL(const char* args, Exec::TStringArray* outStrings);
	static int Static_Bang_Unload(const char* args, Exec::TStringArray* outStrings);

	WebServerModule* mWebServer = nullptr;
	class StackContainerLayoutNode* mStackLayoutNode = nullptr;
	UILayoutNode* mBrowserNode = nullptr;
	std::string mLastWebHookURL;
};
