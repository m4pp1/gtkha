#pragma once
#include "common.h"
#include "Modules/Module.h"

class KeepModule : public Module
{
public:
	KeepModule(const InitParams& initParams);
	~KeepModule();

	virtual void InitMainWindow(const InitMainWindowState& initMainWindowState) override;
	virtual bool CreateUINode(const HNode* hNode, LayoutNode* parentLayoutNode, const LayoutNodeInitData& init, const bool bTest, UILayoutNode** outNode) override;

private:
	class ChildProcess* mServer;
};
