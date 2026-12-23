#include "Modules/Timer/TimerModule.h"
#include "Modules/Media/MediaModule.h"
#include "Modules/Timer/Nodes/TimerUILayoutNode.h"
#include "Util/Config/ConfigFile.h"

REGISTER_MODULE_FACTORY(Timer, TimerModule, TimerModule);

TimerModule::TimerModule(const InitParams& initParams)
	: Module(initParams)
{
	if (const char* alarm = initParams.mModuleConfig.GetValue("onceAlarmCmd"))
		mOnceAlarmCmd = alarm;

	if (const char* alarm = initParams.mModuleConfig.GetValue("repeatAlarmCmd"))
		mRepeatAlarmCmd = alarm;
}

void TimerModule::InitMainWindow(const InitMainWindowState& initMainWindowState)
{
	mMediaModule = ModuleRegistry::Static_Find<MediaModule>();
}

bool TimerModule::CreateUINode(const HNode* hNode, LayoutNode* parentLayoutNode, const LayoutNodeInitData& init, const bool bTest, UILayoutNode** outNode)
{
	if (hNode->mName == "timer")
	{
		if (!bTest)
		{
			TimerUILayoutNode* timer = parentLayoutNode->CreateChild<TimerUILayoutNode>(hNode, init);
			timer->SetModule(this);
			*outNode = timer;
		}
		return true;
	}

	return false;
}

void TimerModule::DuckPlayer(int delta)
{
	if (mMediaModule)
		mMediaModule->GetPlayer().Duck(delta);
}
