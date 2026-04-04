#include "Layout/Node/UI/Compound/ToggleSliderUILayoutNode.h"
#include "Util/Exec.h"

const bool ToggleSliderNoisy = false;

ToggleSliderUILayoutNode::ToggleSliderUILayoutNode()
	: SliderUILayoutNode()
{
	// our caller checks mIsDynamic, so we need to set it here (or ctor)
	mIsDynamic = true;
}

void ToggleSliderUILayoutNode::InternalCreateControls(UIFactory* uiFactory)
{
	mToggle = uiFactory->CreateToggleButton();

	SliderUILayoutNode::InternalCreateControls(uiFactory);
	
	#ifdef USE_BINDING
	PropertyBinding::Bind(this, &mText,    mToggle,  &mToggle->mLabel,   false);
	PropertyBinding::Bind(this, &mPressed, mToggle,  &mToggle->mPressed, USE_BINDING_BIDIRECTIONAL);
	#endif
}

void ToggleSliderUILayoutNode::Worker_InternalRefresh()
{
	SliderUILayoutNode::Worker_InternalRefresh();

	// from ToggleButtonUILayoutNode
	std::string cmd = mCheckCmd.Get();

	int ret = Exec::Run(cmd.c_str(), !ToggleSliderNoisy);
	// grep -c returning a count of 0 returns error code 1, non-zero returns a code of 0
	// ie. the opposite of what you'd expect, so the test should be ==0, rather than !=0
	bool pressed = (ret == 0);

	if (ToggleSliderNoisy)
		printf("ToggleSlider: refresh: %s returned %d (%s)\n", cmd.c_str(), ret, pressed ? "on" : "off");

	// note: USE_BINDING will propogate (Toggles just set the flag, but it was running from a clone)
	// but only update the UIControl data, no gtk logic will run
	{
		std::lock_guard<std::recursive_mutex> lock(mDataMutex);
		//sleep(4); // enable and breakpoint lock in Static_Control_Callback, confirms other thread will wait
		mPressed.Set(pressed);
	}
}

bool ToggleSliderUILayoutNode::Worker_Message(const UINodeMessage& message)
{
	if (message.mChangedControl == mToggle)
	{
		// from ToggleButtonUILayoutNode
		bool pressed;
		{
			std::lock_guard<std::recursive_mutex> lock(mDataMutex);
			pressed = mPressed.Get();
		}

		const char* cmd = pressed ? mPressedCmd.Get() : mReleasedCmd.Get();

		int ret = Exec::Run(cmd, !ToggleSliderNoisy);

		if (ToggleSliderNoisy)
			printf("ToggleSlider: click: %s returned %d\n", cmd, ret);

		// note: we'll leave the button state in the 'new' state and assume it worked
		// rather than Refresh()ing now

		return true;
	}
	else
		return SliderUILayoutNode::Worker_Message(message);
}
