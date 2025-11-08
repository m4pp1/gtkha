#pragma once
#include "common.h"
#include "Modules/Browser/BrowserModule.h"
#include "Loader/Layout/Node/Container/StackLayoutNode.h"

class ChildProcess;

class CEFBrowserModule : public BrowserModule, StackLayoutNode::PageChangedCallback // TODO: file name should match class name
{
public:
	CEFBrowserModule(const InitParams& initParams);

	virtual void InitMainWindow(const InitMainWindowState& initMainWindowState) override;
	virtual void Main_Tick() override;
	virtual void DestroyMainWindow() override;
    virtual void PauseToggled() override;

	// StackLayoutNode::PageChangedCallback
	virtual void OnPageChanged(LayoutNode* oldChild, LayoutNode* newChild) override;

protected:
	virtual void Bang_LoadURL(const char* args) override;
	virtual void Bang_Unload() override;
	virtual UILayoutNode* CreateBrowserNode(const HNode* hNode, LayoutNode* parentLayoutNode, const LayoutNodeInitData& init) override;

private:
	void Send(const std::string& text);

	std::string mExecutablePath;
	UIMain* mUIMain = nullptr;
	GtkWindow* mWindow = nullptr;

	StackLayoutNode* mStackLayoutNode;
	LayoutNode* mHostLayoutNode;
	ChildProcess* mChildProcess = nullptr;
	bool mWaitingForServer = false;
};
