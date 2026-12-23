#pragma once
#include "common.h"
#include "Modules/Module.h"

class MediaModule;

class TimerModule : public Module
{
public:
	TimerModule(const InitParams& initParams);

	virtual void InitMainWindow(const InitMainWindowState& initMainWindowState) override;
	virtual bool CreateUINode(const HNode* hNode, LayoutNode* parentLayoutNode, const LayoutNodeInitData& init, const bool bTest, UILayoutNode** outNode) override;

private:
	MediaModule* mMediaModule = nullptr;
	void DuckPlayer(int delta);

	friend class TimerUILayoutNode;
	std::string mOnceAlarmCmd;
	std::string mRepeatAlarmCmd;
};
