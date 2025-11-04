#include "Loader/Layout/Node/Container/FrameLayoutNode.h"
#include "Loader/Layout/Node/UI/UILayoutNode.h"

void FrameLayoutNode::Static_LayoutLoad(const HNode* hNode, FrameLayoutNode* lNode, const LayoutNodeInitData& init)
{
	for(const HNode* hNodeChild : hNode->mChildren)
	{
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
	return uiMain->GetFactory()->CreateFrame(nullptr); // TODO: should be optional, per CreateGridContainer()
}

UIContainer::Setup* FrameLayoutNode::Container_CreateSetup(UIMain* uiMain)
{
	return new UIFrame::Setup();
}

void FrameLayoutNode::Container_AddChild(UIMain* uiMain, UIContainer::Setup* setup, LayoutNode* childNode, UIControl* childRoot)
{
	UIFrame::Setup* frameSetup = (UIFrame::Setup*)setup;
	frameSetup->AddChild(childRoot);
}

void FrameLayoutNode::Container_Apply(UIMain* uiMain, UIContainer* rootControl, UIContainer::Setup* setup)
{
	UIFrame* frameContainer = (UIFrame*)rootControl;
	UIFrame::Setup* frameSetup = (UIFrame::Setup*)setup;

	uiMain->ContainerApply(*frameContainer, *frameSetup);
}
