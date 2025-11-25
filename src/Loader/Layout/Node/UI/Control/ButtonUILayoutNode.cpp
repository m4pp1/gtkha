#include "Loader/Layout/Node/UI/Control/ButtonUILayoutNode.h"
#include "Loader/Layout/Node/Container/RadioGroupLinearContainerLayoutNode.h"
#include "Util/Exec.h"

//
// BaseButtonUILayoutNode
//

void BaseButtonUILayoutNode::InternalCreateControls(UIFactory* uiFactory)
{
	mButton = CreateButton(uiFactory);
	ResizeButton();

	#ifdef USE_BINDING
	PropertyBinding::Bind(this, &mText,    mButton, &mButton->mLabel,   false);
	#endif
}


//
// ButtonUILayoutNode
//

ButtonUILayoutNode::ButtonUILayoutNode()
	: BaseButtonUILayoutNode()
{
}

bool ButtonUILayoutNode::Load(const HNode* hNode, const LayoutNodeInitData& init)
{
	if (!UILayoutNode::Load(hNode, init))
		return false;

	if (strlen(mIsEnabledCmd.Get()))
		mIsDynamic = true;

	return true;
}

UIButton* ButtonUILayoutNode::CreateButton(UIFactory* uiFactory)
{
	return uiFactory->CreateButton();
}

void ButtonUILayoutNode::InternalCreateControls(UIFactory* uiFactory)
{
	BaseButtonUILayoutNode::InternalCreateControls(uiFactory);

	#ifdef USE_BINDING
	//PropertyBinding::Bind(this, &mEnabled, mButton, &mButton->mEnabled, false); // it isn't a Property
	#endif
}

void ButtonUILayoutNode::Worker_InternalRefresh()
{
#if 1
	if (const char* cmd = mIsEnabledCmd.Get(); strlen(cmd))
	{
		Exec::TStringArray lines;
		bool enabled = false;
		int ret = Exec::Run(cmd, false, &lines);
		if (ret == 0)
			if (lines.size())
			{
				std::lock_guard<std::recursive_mutex> lock(mDataMutex);

				if (!strcmp(lines[0].c_str(), "1"))
					enabled = true;
			}

		// really this should use property binding, we shouldn't be changing UIControl state here
		mButton->mEnabled = enabled;
	}
#else
	mButton->mEnabled = mTemp;
	mTemp = !mTemp;
#endif
}

bool ButtonUILayoutNode::Worker_Message(const UINodeMessage& message)
{
	const char* cmd = mClickCmd.Get();

	int ret = Exec::Run(cmd, !ButtonsNoisy);

	if (ButtonsNoisy)
		printf("Buttons: click: %s returned %d\n", cmd, ret);

	return true;
}

//
// ToggleButtonUILayoutNode
//

ToggleButtonUILayoutNode::ToggleButtonUILayoutNode()
	: BaseButtonUILayoutNode()
{
	// our caller checks mIsDynamic, so we need to set it here (or ctor)
	mIsDynamic = true;
}

UIButton* ToggleButtonUILayoutNode::CreateButton(UIFactory* uiFactory)
{
	return uiFactory->CreateToggleButton();
}

void ToggleButtonUILayoutNode::InternalCreateControls(UIFactory* uiFactory)
{
	BaseButtonUILayoutNode::InternalCreateControls(uiFactory);

	#ifdef USE_BINDING
	PropertyBinding::Bind(this, &mEnabled, mButton, &mButton->mPressed, USE_BINDING_BIDIRECTIONAL);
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

	int ret = Exec::Run(cmd.c_str(), !TogglesNoisy);
	// grep -c returning a count of 0 returns error code 1, non-zero returns a code of 0
	// ie. the opposite of what you'd expect, so the test should be ==0, rather than !=0
	bool enabled = (ret == 0);

	if (TogglesNoisy)
		printf("Toggles: refresh: %s returned %d (%s)\n", cmd.c_str(), ret, enabled ? "on" : "off");

	// note: USE_BINDING will propogate (Toggles just set the flag, but it was running from a clone)
	// but only update the UIControl data, no gtk logic will run
	{
		std::lock_guard<std::recursive_mutex> lock(mDataMutex);
		//sleep(4); // enable and breakpoint lock in Static_Control_Callback, confirms other thread will wait
		mEnabled.Set(enabled);
	}
}

bool ToggleButtonUILayoutNode::Worker_Message(const UINodeMessage& message)
{
	bool pressed;
	{
		std::lock_guard<std::recursive_mutex> lock(mDataMutex);
		pressed = mEnabled.Get();
	}

	const char* cmd = pressed ? mEnableCmd.Get() : mDisableCmd.Get();

	int ret = Exec::Run(cmd, !TogglesNoisy);

	if (TogglesNoisy)
		printf("Toggles: click: %s returned %d\n", cmd, ret);

	// note: we'll leave the button state in the 'new' state and assume it worked
	// rather than Refresh()ing now

	return true;
}

//
// RadioButtonUILayoutNode
//

RadioButtonUILayoutNode::RadioButtonUILayoutNode()
	: ToggleButtonUILayoutNode()
{
}

bool RadioButtonUILayoutNode::Load(const HNode* hNode, const LayoutNodeInitData& init)
{
	if (mParentNode->Layout_GetType() == RadioGroupLinearContainerLayoutNode::Layout_NodeType)
		mInRadioGroup = true;

	return ToggleButtonUILayoutNode::Load(hNode, init);
}

UIButton* RadioButtonUILayoutNode::CreateButton(UIFactory* uiFactory)
{
	return uiFactory->CreateRadioButton(UIButton::EChildType::Text, nullptr, true);
}

void RadioButtonUILayoutNode::Worker_InternalRefresh()
{
	// 'else' requires custom logic
	if (mElse.Get())
	{
		bool anySelected = false;
		LayoutNode* lastSibling = nullptr;
		for(LayoutNode* sibling : GetSiblings())
		{
			if (sibling != this && sibling->Layout_GetType() == RadioButtonUILayoutNode::Layout_NodeType)
			{
				RadioButtonUILayoutNode* radioSibling = (RadioButtonUILayoutNode*)sibling;
				if (radioSibling->mEnabled.Get())
					anySelected = true;
			}

			lastSibling = sibling;
		}
		assertm(lastSibling == this, "%s: else radio button was not the last radio in its parent", mID.c_str()); // not strictly a requirement, but is sane

		mEnabled.Set(!anySelected);
	}

	// if we're in a radio group, that group will update our mEnabled flag (instead of us running mCheckCmd), so early out
	if (mInRadioGroup)
		return;

	ToggleButtonUILayoutNode::Worker_InternalRefresh();
}

bool RadioButtonUILayoutNode::Worker_Message(const UINodeMessage& message)
{
	bool pressed;
	{
		std::lock_guard<std::recursive_mutex> lock(mDataMutex);
		pressed = mEnabled.Get();
	}

	// ignore 'unpressed' events
	if (pressed == false)
		return true;

	return ToggleButtonUILayoutNode::Worker_Message(message);
}
