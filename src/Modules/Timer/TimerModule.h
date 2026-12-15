#pragma once
#include "common.h"
#include "Modules/Module.h"

class TimerModule : public Module
{
public:
	TimerModule(const InitParams& initParams);

	virtual bool CreateUINode(const HNode* hNode, LayoutNode* parentLayoutNode, const LayoutNodeInitData& init, const bool bTest, UILayoutNode** outNode) override;

private:
	friend class TimerUILayoutNode;
	std::string mOnceAlarmCmd;
	std::string mRepeatAlarmCmd;
};
