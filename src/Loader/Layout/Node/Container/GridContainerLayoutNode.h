#pragma once
#include "common.h"
#include "Loader/Layout/Node/Container/ContainerLayoutNode.h"

class GridContainerLayoutNode : public ContainerLayoutNode
{
public:
	static void Static_LayoutLoad(const HNode* hNode, struct GridContainerLayoutNode* lNode, const LayoutNodeInitData& init);

	GridContainerLayoutNode() : ContainerLayoutNode() {}

	static constexpr int Layout_NodeType = 'GRID';
	virtual int Layout_GetType() const override { return Layout_NodeType; }

protected:
	virtual UIControl* CreateRootControl(UIMain* uiMain) override;
	virtual UIContainer::Setup* Container_CreateSetup(UIMain* uiMain) override;
	virtual void Container_AddChild(UIMain* uiMain, UIContainer::Setup* setup, LayoutNode* childNode, UIControl* childRoot) override;
	virtual void Container_Apply(UIMain* uiMain, UIContainer* rootControl, UIContainer::Setup* setup) override;

private:
	std::map<LayoutNode*, int> mChildToColumn;
};
