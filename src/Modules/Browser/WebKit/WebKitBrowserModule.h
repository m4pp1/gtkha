#pragma once
#include "common.h"
#include "Modules/Browser/BrowserModule.h"

class WebKitBrowserModule : public BrowserModule // TODO: file name should match class name
{
public:
	WebKitBrowserModule(const InitParams& initParams);

	virtual void InitMainWindow(const InitMainWindowState& initMainWindowState) override;
	virtual void Bang_Unload() override;
    virtual void PauseToggled() override;

protected:
	virtual void Bang_LoadURL(const char* args) override;
	virtual UILayoutNode* CreateBrowserNode(const HNode* hNode, LayoutNode* parentLayoutNode, const LayoutNodeInitData& init) override;

private:
	class WebKitUILayoutNode* mHostLayoutNode;
};
