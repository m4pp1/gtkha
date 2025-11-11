#include "Loader/Layout/Node/Container/FrameLayoutNode.h"
#include "Loader/Layout/Node/UI/UILayoutNode.h"

void FrameLayoutNode::Static_LayoutLoad(const HNode* hNode, FrameLayoutNode* lNode, const LayoutNodeInitData& init)
{
	for(const HNode* hNodeChild : hNode->mChildren)
	{
		if (Static_CreateChild(hNodeChild, lNode, init, true, nullptr))
			;
		else
			LayoutLoad_Fail(hNodeChild);
	}
}

bool FrameLayoutNode::Load(const HNode* hNode, const LayoutNodeInitData& init)
{
	if (!LayoutNode::Load(hNode, init))
		return false;

	return true;
}

UIControl* FrameLayoutNode::CreateRootControl(UIMain* uiMain)
{
	return uiMain->GetFactory()->CreateFrameContainer();
}

UIContainer::Setup* FrameLayoutNode::Container_CreateSetup(UIMain* uiMain)
{
	return new UIFrameContainer::Setup();
}

void FrameLayoutNode::Container_AddChild(UIMain* uiMain, UIContainer::Setup* setup, LayoutNode* childNode, UIControl* childRoot)
{
	UIFrameContainer::Setup* frameSetup = (UIFrameContainer::Setup*)setup;
	frameSetup->AddChild(childRoot);
}

void FrameLayoutNode::Container_Apply(UIMain* uiMain, UIContainer* rootControl, UIContainer::Setup* setup)
{
	UIFrameContainer* frameContainer = (UIFrameContainer*)rootControl;
	UIFrameContainer::Setup* frameSetup = (UIFrameContainer::Setup*)setup;

	uiMain->ContainerApply(*frameContainer, *frameSetup);
}
