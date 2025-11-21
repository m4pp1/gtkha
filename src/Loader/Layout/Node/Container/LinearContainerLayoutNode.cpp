#include "Loader/Layout/Node/Container/LinearContainerLayoutNode.h"

void LinearContainerLayoutNode::Static_LayoutLoad(const HNode* hNode, LinearContainerLayoutNode* lNode, const LayoutNodeInitData& init)
{
	for(const HNode* hNodeChild : hNode->mChildren)
	{
		if (Static_CreateChild(hNodeChild, lNode, init, true, nullptr))
			;
		else
			LayoutLoad_Fail(hNodeChild);
	}
}

bool LinearContainerLayoutNode::Load(const HNode* hNode, const LayoutNodeInitData& init)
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

	hNode->GetBool("homogenous", mHomogenous);
		
	return true;
}

UIControl* LinearContainerLayoutNode::CreateRootControl(UIMain* uiMain)
{
	return uiMain->GetFactory()->CreateBoxContainer(mOrientation);
}

UIContainer::Setup* LinearContainerLayoutNode::Container_CreateSetup(UIMain* uiMain)
{
	return new UIBoxContainer::Setup(mSpacing, mHomogenous);
}

void LinearContainerLayoutNode::Container_AddChild(UIMain* uiMain, UIContainer::Setup* setup, LayoutNode* childNode, UIControl* childRoot)
{
	bool packExpand = false;
	bool packFill = false;
	int packPadding = 0;//5; // previously we used grid, which assumed spacing 0
	if (childNode->mPackingForParent.mFill)
		packExpand = packFill = true;

	UIBoxContainer::Setup* boxSetup = (UIBoxContainer::Setup*)setup;
	boxSetup->AddChild(childRoot, packExpand, packFill, packPadding);
}

void LinearContainerLayoutNode::Container_Apply(UIMain* uiMain, UIContainer* rootControl, UIContainer::Setup* setup)
{
	UIBoxContainer*	boxContainer = (UIBoxContainer*)rootControl;
	UIBoxContainer::Setup* boxSetup = (UIBoxContainer::Setup*)setup;

	uiMain->ContainerApply(*boxContainer, *boxSetup);
}
