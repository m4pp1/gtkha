#include "Loader/Layout/Node/Container/ScrollableContainerLayoutNode.h"

void ScrollableContainerLayoutNode::Static_LayoutLoad(const HNode* hNode, ScrollableContainerLayoutNode* lNode, const LayoutNodeInitData& init)
{
	for(const HNode* hNodeChild : hNode->mChildren)
	{
		if (Static_CreateChild(hNodeChild, lNode, init, true, nullptr))
			;
		else
			LayoutLoad_Fail(hNodeChild);
	}
}

bool ScrollableContainerLayoutNode::Load(const HNode* hNode, const LayoutNodeInitData& init)
{
	if (!LayoutNode::Load(hNode, init))
		return false;

	if (const char* value = hNode->GetValue("hscroll"))
		mHScroll = true;
	if (const char* value = hNode->GetValue("vscroll"))
		mVScroll = true;

	assertm(mHScroll || mVScroll, "%s: ScrollableContainerLayoutNode with neither hscroll or vscroll set\n", hNode->GetID());

	return true;
}

UIControl* ScrollableContainerLayoutNode::CreateRootControl(UIMain* uiMain)
{
	return uiMain->GetFactory()->CreateScrollableContainer();
}

UIContainer::Setup* ScrollableContainerLayoutNode::Container_CreateSetup(UIMain* uiMain)
{
	return new UIScrollableContainer::Setup(mHScroll, mVScroll);
}

void ScrollableContainerLayoutNode::Container_AddChild(UIMain* uiMain, UIContainer::Setup* setup, LayoutNode* childNode, UIControl* childRoot)
{
	UIScrollableContainer::Setup* scrollableSetup = (UIScrollableContainer::Setup*)setup;
	scrollableSetup->AddChild(childRoot);
}

void ScrollableContainerLayoutNode::Container_Apply(UIMain* uiMain, UIContainer* rootControl, UIContainer::Setup* setup)
{
	UIScrollableContainer*	scrollableContainer = (UIScrollableContainer*)rootControl;
	UIScrollableContainer::Setup* scrollableSetup = (UIScrollableContainer::Setup*)setup;

	uiMain->ContainerApply(*scrollableContainer, *scrollableSetup);
}
