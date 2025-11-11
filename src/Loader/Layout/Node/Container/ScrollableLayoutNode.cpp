#include "Loader/Layout/Node/Container/ScrollableLayoutNode.h"
#include "Loader/Layout/Node/Container/LinearLayoutNode.h"
#include "Loader/Layout/Node/Container/GridLayoutNode.h"
#include "Loader/Layout/Node/Container/FrameLayoutNode.h"
#include "Loader/Layout/Node/Misc/SeparatorLayoutNode.h"
#include "Loader/Layout/Node/Device/DeviceLayoutNode.h"
#include "Loader/Layout/Node/UI/UILayoutNode.h"

void ScrollableLayoutNode::Static_LayoutLoad(const HNode* hNode, ScrollableLayoutNode* lNode, const LayoutNodeInitData& init)
{
	for(const HNode* hNodeChild : hNode->mChildren)
	{
		if (hNodeChild->mName == "grid")
			GridLayoutNode::Static_LayoutLoad(hNodeChild, lNode->CreateChild<GridLayoutNode>(hNodeChild, init), init);
		else if (hNodeChild->mName == "frame")
			FrameLayoutNode::Static_LayoutLoad(hNodeChild, lNode->CreateChild<FrameLayoutNode>(hNodeChild, init), init);
		else if (hNodeChild->mName == "linear")
			LinearLayoutNode::Static_LayoutLoad(hNodeChild, lNode->CreateChild<LinearLayoutNode>(hNodeChild, init), init);
		else if (hNodeChild->mName == "separator")
			SeparatorLayoutNode::Static_LayoutLoad(hNodeChild, lNode->CreateChild<SeparatorLayoutNode>(hNodeChild, init), init);
		else if (UILayoutNode::Static_SupportsName(hNodeChild))
			UILayoutNode::Static_Create(hNodeChild, lNode, init);
		else if (DeviceLayoutNode* lChildNode = lNode->CreateChild<DeviceLayoutNode>(hNodeChild, init))
			;
		else
			LayoutLoad_Fail(hNodeChild);
	}
}

bool ScrollableLayoutNode::Load(const HNode* hNode, const LayoutNodeInitData& init)
{
	if (!LayoutNode::Load(hNode, init))
		return false;

	if (const char* value = hNode->GetValue("hscroll"))
		mHScroll = true;
	if (const char* value = hNode->GetValue("vscroll"))
		mVScroll = true;

	assertm(mHScroll || mVScroll, "%s: ScrollableLayoutNode with neither hscroll or vscroll set\n", hNode->GetID());

	return true;
}

UIControl* ScrollableLayoutNode::CreateRootControl(UIMain* uiMain)
{
	return uiMain->GetFactory()->CreateScrollableContainer();
}

UIContainer::Setup* ScrollableLayoutNode::Container_CreateSetup(UIMain* uiMain)
{
	return new UIScrollableContainer::Setup(mHScroll, mVScroll);
}

void ScrollableLayoutNode::Container_AddChild(UIMain* uiMain, UIContainer::Setup* setup, LayoutNode* childNode, UIControl* childRoot)
{
	UIScrollableContainer::Setup* scrollableSetup = (UIScrollableContainer::Setup*)setup;
	scrollableSetup->AddChild(childRoot);
}

void ScrollableLayoutNode::Container_Apply(UIMain* uiMain, UIContainer* rootControl, UIContainer::Setup* setup)
{
	UIScrollableContainer*	scrollableContainer = (UIScrollableContainer*)rootControl;
	UIScrollableContainer::Setup* scrollableSetup = (UIScrollableContainer::Setup*)setup;

	uiMain->ContainerApply(*scrollableContainer, *scrollableSetup);
}
