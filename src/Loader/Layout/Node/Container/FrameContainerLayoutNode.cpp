#include "Loader/Layout/Node/Container/FrameContainerLayoutNode.h"
#include "Loader/Layout/Node/UI/UILayoutNode.h"

void FrameContainerLayoutNode::Static_LayoutLoad(const HNode* hNode, FrameContainerLayoutNode* lNode, const LayoutNodeInitData& init)
{
	for(const HNode* hNodeChild : hNode->mChildren)
	{
		if (Static_CreateChild(hNodeChild, lNode, init, true, nullptr))
			;
		else
			LayoutLoad_Fail(hNodeChild);
	}
}

bool FrameContainerLayoutNode::Load(const HNode* hNode, const LayoutNodeInitData& init)
{
	if (!LayoutNode::Load(hNode, init))
		return false;

	return true;
}

UIControl* FrameContainerLayoutNode::CreateRootControl(UIMain* uiMain)
{
	return uiMain->GetFactory()->CreateFrameContainer();
}

UIContainer::Setup* FrameContainerLayoutNode::Container_CreateSetup(UIMain* uiMain)
{
	return new UIFrameContainer::Setup();
}

void FrameContainerLayoutNode::Container_AddChild(UIMain* uiMain, UIContainer::Setup* setup, LayoutNode* childNode, UIControl* childRoot)
{
	UIFrameContainer::Setup* frameSetup = (UIFrameContainer::Setup*)setup;
	frameSetup->AddChild(childRoot);
}

void FrameContainerLayoutNode::Container_Apply(UIMain* uiMain, UIContainer* rootControl, UIContainer::Setup* setup)
{
	UIFrameContainer* frameContainer = (UIFrameContainer*)rootControl;
	UIFrameContainer::Setup* frameSetup = (UIFrameContainer::Setup*)setup;

	uiMain->ContainerApply(*frameContainer, *frameSetup);
}
