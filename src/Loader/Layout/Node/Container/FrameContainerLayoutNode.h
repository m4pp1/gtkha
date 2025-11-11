#pragma once
#include "common.h"
#include "Loader/Layout/Node/Container/ContainerLayoutNode.h"

class FrameContainerLayoutNode : public ContainerLayoutNode
{
public:
	static void Static_LayoutLoad(const HNode* hNode, FrameContainerLayoutNode* lNode, const LayoutNodeInitData& init);

	FrameContainerLayoutNode() : ContainerLayoutNode() {}
	virtual bool Load(const HNode* hNode, const LayoutNodeInitData& init) override;

	static constexpr int Layout_NodeType = 'FRAM';
	virtual int Layout_GetType() const override { return Layout_NodeType; }

protected:
	virtual UIControl* CreateRootControl(UIMain* uiMain) override;
	virtual UIContainer::Setup* Container_CreateSetup(UIMain* uiMain) override;
	virtual void Container_AddChild(UIMain* uiMain, UIContainer::Setup* setup, LayoutNode* childNode, UIControl* childRoot) override;
	virtual void Container_Apply(UIMain* uiMain, UIContainer* rootControl, UIContainer::Setup* setup) override;

private:
	EOrientation mOrientation = EOrientation::Vertical;
	int mSpacing = 0;
};
