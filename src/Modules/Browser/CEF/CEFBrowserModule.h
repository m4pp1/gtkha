#pragma once
#include "common.h"
#include "Modules/Browser/BrowserModule.h"
#include "Layout/Node/Container/StackContainerLayoutNode.h"

class ChildProcess;

class CEFBrowserModule : public BrowserModule, StackContainerLayoutNode::PageChangedCallback // TODO: file name should match class name
{
public:
	CEFBrowserModule(const InitParams& initParams);

	virtual void InitMainWindow(const InitMainWindowState& initMainWindowState) override;
	virtual void Main_Tick(float dt) override;
	virtual void DestroyMainWindow() override;
    virtual void PauseToggled() override;

	// StackContainerLayoutNode::PageChangedCallback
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

	StackContainerLayoutNode* mStackLayoutNode;
	LayoutNode* mHostLayoutNode;
	ChildProcess* mChildProcess = nullptr;
	bool mWaitingForServer = false;
};
