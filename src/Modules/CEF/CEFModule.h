#pragma once
#include "common.h"
//#include "Modules/Media/MediaModule.h"
#include "Modules/Module.h"
#include "Loader/Layout/Node/Container/StackLayoutNode.h"
#include "Util/Exec.h"

class ChildProcess;

class CEFBrowserModule : public Module, StackLayoutNode::PageChangedCallback
{
public:
	CEFBrowserModule(const InitParams& initParams);

	virtual void InitMainWindow(const InitMainWindowState& initMainWindowState) override;
	virtual void Main_Tick() override;
	virtual void DestroyMainWindow() override;
    virtual void PauseToggled() override;

	// StackLayoutNode::PageChangedCallback
	virtual void OnPageChanged(LayoutNode* oldChild, LayoutNode* newChild) override;

private:
	static int Static_Bang_LoadURL(const char* args, Exec::TStringArray* outStrings);
	void Bang_LoadURL(const char* args);

private:
	StackLayoutNode* mStackLayoutNode;
	LayoutNode* mHostLayoutNode;
	ChildProcess* mChildProcess = nullptr;
	bool mWaitingForServer = false;
};
