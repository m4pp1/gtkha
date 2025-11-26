#include "Loader/Layout/Node/UI/Control/Button/RadioButtonUILayoutNode.h"
#include "Loader/Layout/Node/Container/RadioGroupLinearContainerLayoutNode.h"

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
				if (radioSibling->mPressed.Get())
					anySelected = true;
			}

			lastSibling = sibling;
		}
		assertm(lastSibling == this, "%s: else radio button was not the last radio in its parent", mID.c_str()); // not strictly a requirement, but is sane

		mPressed.Set(!anySelected);
	}

	// if we're in a radio group, that group will update our mPressed flag (instead of us running mCheckCmd), so early out
	if (mInRadioGroup)
		return;

	ToggleButtonUILayoutNode::Worker_InternalRefresh();
}

bool RadioButtonUILayoutNode::Worker_Message(const UINodeMessage& message)
{
	bool pressed;
	{
		std::lock_guard<std::recursive_mutex> lock(mDataMutex);
		pressed = mPressed.Get();
	}

	// ignore 'unpressed' events
	if (pressed == false)
		return true;

	return ToggleButtonUILayoutNode::Worker_Message(message);
}
