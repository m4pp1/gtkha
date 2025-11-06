#pragma once
#include "common.h"
#include "Loader/Layout/Node/LayoutNode.h"

class GridLayoutNode : public LayoutNode
{
public:
	static void Static_LayoutLoad(const HNode* hNode, struct GridLayoutNode* lNode, const LayoutNodeInitData& init);

	GridLayoutNode() : LayoutNode() {}

	static constexpr int Layout_NodeType = 'GRID';
	virtual int Layout_GetType() const override { return Layout_NodeType; }

protected:
	virtual UIControl* CreateRootControl(UIMain* uiMain) override;
	virtual bool Container_Is() override { return true; }
	virtual UIContainer::Setup* Container_CreateSetup(UIMain* uiMain) override;
	virtual void Container_AddChild(UIMain* uiMain, UIContainer::Setup* setup, LayoutNode* childNode, UIControl* childRoot) override;
	virtual void Container_Apply(UIMain* uiMain, UIContainer* rootControl, UIContainer::Setup* setup) override;

private:
	std::map<LayoutNode*, int> mChildToColumn;
};
