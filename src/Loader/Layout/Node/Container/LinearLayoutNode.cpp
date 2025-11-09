#include "Loader/Layout/Node/Container/LinearLayoutNode.h"
#include "Loader/Layout/Node/Container/GridLayoutNode.h"
#include "Loader/Layout/Node/Container/FrameLayoutNode.h"
#include "Loader/Layout/Node/Container/ScrollableLayoutNode.h"
#include "Loader/Layout/Node/Misc/SeparatorLayoutNode.h"
#include "Loader/Layout/Node/Device/DeviceLayoutNode.h"
#include "Loader/Layout/Node/UI/UILayoutNode.h"

void LinearLayoutNode::Static_LayoutLoad(const HNode* hNode, LinearLayoutNode* lNode, const LayoutNodeInitData& init)
{
	for(const HNode* hNodeChild : hNode->mChildren)
	{
		if (hNodeChild->mName == "grid")
			GridLayoutNode::Static_LayoutLoad(hNodeChild, lNode->CreateChild<GridLayoutNode>(hNodeChild, init), init);
		else if (hNodeChild->mName == "frame")
			FrameLayoutNode::Static_LayoutLoad(hNodeChild, lNode->CreateChild<FrameLayoutNode>(hNodeChild, init), init);
		else if (hNodeChild->mName == "linear")
			Static_LayoutLoad(hNodeChild, lNode->CreateChild<LinearLayoutNode>(hNodeChild, init), init);
		else if (hNodeChild->mName == "scrollable")
			ScrollableLayoutNode::Static_LayoutLoad(hNodeChild, lNode->CreateChild<ScrollableLayoutNode>(hNodeChild, init), init);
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

bool LinearLayoutNode::Load(const HNode* hNode, const LayoutNodeInitData& init)
{
	if (!LayoutNode::Load(hNode, init))
		return false;

	if (const char* value = hNode->GetValue("orient"))
	{
		bool ok = OrientationFromString(value, mOrientation);
		assert(ok);
	}

	if (const char* value = hNode->GetValue("spacing"))
		mSpacing = atoi(value);

	return true;
}

UIControl* LinearLayoutNode::CreateRootControl(UIMain* uiMain)
{
	return uiMain->GetFactory()->CreateBoxContainer(mOrientation);
}

UIContainer::Setup* LinearLayoutNode::Container_CreateSetup(UIMain* uiMain)
{
	return new UIBoxContainer::Setup(mSpacing);
}

void LinearLayoutNode::Container_AddChild(UIMain* uiMain, UIContainer::Setup* setup, LayoutNode* childNode, UIControl* childRoot)
{
	bool packExpand = false;
	bool packFill = false;
	int packPadding = 0;//5; // previously we used grid, which assumed spacing 0
	if (childNode->mPackingForParent.mFill)
		packExpand = packFill = true;

	UIBoxContainer::Setup* boxSetup = (UIBoxContainer::Setup*)setup;
	boxSetup->AddChild(childRoot, packExpand, packFill, packPadding);
}

void LinearLayoutNode::Container_Apply(UIMain* uiMain, UIContainer* rootControl, UIContainer::Setup* setup)
{
	UIBoxContainer*	boxContainer = (UIBoxContainer*)rootControl;
	UIBoxContainer::Setup* boxSetup = (UIBoxContainer::Setup*)setup;

	uiMain->ContainerApply(*boxContainer, *boxSetup);
}
