#include "Layout/Node/UI/Control/Button/ToggleButtonUILayoutNode.h"
#include "Util/Exec.h"

const bool TogglesNoisy = false;

std::vector<ToggleButtonUILayoutNode*> ToggleButtonUILayoutNode::gToggles;
std::string gNoop = "!noop";

ToggleButtonUILayoutNode::ToggleButtonUILayoutNode()
	: BaseButtonUILayoutNode()
{
	// our caller checks mIsDynamic, so we need to set it here (or ctor)
	mIsDynamic = true;

	gToggles.push_back(this);
	Exec::RegisterBang("button_is_pressed", Bang_ButtonIsPressed);
}

ToggleButtonUILayoutNode::~ToggleButtonUILayoutNode()
{
	std::vector<ToggleButtonUILayoutNode*>::iterator iter = std::find(gToggles.begin(), gToggles.end(), this);
	if (iter != gToggles.end())
		gToggles.erase(iter);
}

UIButton* ToggleButtonUILayoutNode::CreateButton(UIFactory* uiFactory)
{
	return uiFactory->CreateToggleButton();
}

void ToggleButtonUILayoutNode::InternalCreateControls(UIFactory* uiFactory)
{
	BaseButtonUILayoutNode::InternalCreateControls(uiFactory);

	#ifdef USE_BINDING
	PropertyBinding::Bind(this, &mPressed, mButton, &mButton->mPressed, USE_BINDING_BIDIRECTIONAL);
	#endif
}

// implementation note:
// - Toggles used the original class design, where Refresh created a clone of the class,
//   ran refresh on it on the worker thread, then did a copy back on the main thread.
// - In an attempt to reduce copying, UINode runs the worker update on the live data.
//   However, this means state is updated immediately and also risks threading issues.
// - We workaround the threading issues with mDataMutex, but the UIControl state
//   will still be updated immediately due to the binding.
//   Note that the UIControl state won't be copied back to gtk until the 
//   refresh completes on the main thread though
// - I toyed with the idea of 'lazy bindings', which are similar to bindings,
//   but copied at a later date (eg. end of refresh). I don't think that helps us here,
//   though maybe it's more useful when we can read from Sources
void ToggleButtonUILayoutNode::Worker_InternalRefresh()
{
	std::string cmd = mCheckCmd.Get();
	if (cmd == gNoop)
	{
		// !noop: definitely don't affect mPressed
	}
	else
	{
		int ret = Exec::Run(cmd.c_str(), !TogglesNoisy);
		// grep -c returning a count of 0 returns error code 1, non-zero returns a code of 0
		// ie. the opposite of what you'd expect, so the test should be ==0, rather than !=0
		bool pressed = (ret == 0);

		if (TogglesNoisy)
			printf("Toggles: refresh: %s returned %d (%s)\n", cmd.c_str(), ret, pressed ? "on" : "off");

		// note: USE_BINDING will propogate (Toggles just set the flag, but it was running from a clone)
		// but only update the UIControl data, no gtk logic will run
		{
			std::lock_guard<std::recursive_mutex> lock(mDataMutex);
			//sleep(4); // enable and breakpoint lock in Static_Control_Callback, confirms other thread will wait
			mPressed.Set(pressed);
		}
	}
}

bool ToggleButtonUILayoutNode::Worker_Message(const UINodeMessage& message)
{
	bool pressed;
	{
		std::lock_guard<std::recursive_mutex> lock(mDataMutex);
		pressed = mPressed.Get();
	}

	const char* cmd = pressed ? mPressedCmd.Get() : mReleasedCmd.Get();
	if (gNoop == cmd)
	{
		// !noop: it's less important if we don't do anything here
	}
	else
	{
		int ret = Exec::Run(cmd, !TogglesNoisy);

		if (TogglesNoisy)
			printf("Toggles: click: %s returned %d\n", cmd, ret);
	}

	// note: we'll leave the button state in the 'new' state and assume it worked
	// rather than Refresh()ing now

	return true;
}

int ToggleButtonUILayoutNode::Bang_ButtonIsPressed(const char* args, Exec::TStringArray* outStrings)
{
	for(ToggleButtonUILayoutNode* toggle : gToggles)
	{
		std::lock_guard<std::recursive_mutex> lock(toggle->mDataMutex);
		const std::string& alias = toggle->mAlias;

		if (alias.length() && alias == args)
			return toggle->mPressed.Get() ? 0 : 1;
	}
	
	return 1;
}
