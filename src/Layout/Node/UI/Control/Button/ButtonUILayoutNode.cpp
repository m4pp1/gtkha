#include "Layout/Node/UI/Control/Button/ButtonUILayoutNode.h"
#include "Util/Exec.h"

static constexpr bool ButtonsNoisy = false;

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
		int ret = Exec::Run(cmd, false, &lines);
		bool enabled = (ret == 0);

		// really this should use property binding, we shouldn't be changing UIControl state here
		{
			std::lock_guard<std::recursive_mutex> lock(mDataMutex);
			mButton->mEnabled = enabled;
		}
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
