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

		// abort, otherwise we risk running an empty command and setting mPressed
		return;
	}

	// if we're in a radio group, that group will update our mPressed flag (instead of us running mCheckCmd), so early out
	if (mInRadioGroup)
		return;

	ToggleButtonUILayoutNode::Worker_InternalRefresh();
}

std::recursive_mutex* RadioButtonUILayoutNode::GetParentDataMutex()
{
	if (mInRadioGroup)
	{
		RadioGroupLinearContainerLayoutNode* parent = (RadioGroupLinearContainerLayoutNode*)mParentNode;
		return &parent->GetLockMutex();
	}

	return nullptr;
}

void RadioButtonUILayoutNode::UIEvent(UIControl* control, UINodeMessage& outMessage)
{
	ToggleButtonUILayoutNode::UIEvent(control, outMessage);

	// prevent refreshes while our 'set' runs
	// - note this isn't filtered by "pressed" because the equivalent decrease in Worker_Message() isn't either
	ModifyRelatedLockCounts(1);
}

bool RadioButtonUILayoutNode::Worker_Message(const UINodeMessage& message)
{
	bool pressed;
	{
		std::lock_guard<std::recursive_mutex> lock(mDataMutex);
		pressed = mPressed.Get();
	}

	bool processed = true;

	// only run logic for 'pressed' events (ignore 'released' events)
	if (pressed)
		processed = ToggleButtonUILayoutNode::Worker_Message(message);

	// restore refreshes
	ModifyRelatedLockCounts(-1);

	return processed;
}

void RadioButtonUILayoutNode::ModifyRelatedLockCounts(int delta)
{
	RadioGroupLinearContainerLayoutNode* parent = nullptr;

	// if we are grouped, modify the parent
	// - note: we lock the parent mutex for the duration of this change
	//   which is consistent with the mutex locking scheme of RadioGroupLinearContainerLayoutNode::Worker_Refresh() itself
	//   ie. { lock parent; foreach(child) lock; unlock parent }
	if (mInRadioGroup)
	{
		parent = (RadioGroupLinearContainerLayoutNode*)mParentNode;
		parent->GetLockMutex().lock();
		parent->ModifyLockCount(delta);
	}

	// modify our siblings (due to our callers this will cause us to get double bumped: all that matters is overall lock vs unlock changes are consistent)
	for(LayoutNode* sibling : GetSiblings())
		if (sibling->Layout_GetType() == RadioButtonUILayoutNode::Layout_NodeType)
		{
			RadioButtonUILayoutNode* radioSibling = (RadioButtonUILayoutNode*)sibling;

			std::lock_guard<std::recursive_mutex> lock(radioSibling->mDataMutex);
			radioSibling->mLockCount += delta;
		}

	if (parent)
		parent->GetLockMutex().unlock();
}
