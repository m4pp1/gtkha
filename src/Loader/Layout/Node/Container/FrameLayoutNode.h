#pragma once
#include "common.h"
#include "Loader/Layout/Node/LayoutNode.h"

class FrameLayoutNode : public LayoutNode
{
public:
	static void Static_LayoutLoad(const HNode* hNode, FrameLayoutNode* lNode, const LayoutNodeInitData& init);

	FrameLayoutNode() : LayoutNode() {}
	virtual bool Load(const HNode* hNode, const LayoutNodeInitData& init) override;

	static constexpr int Layout_NodeType = 'FRAM';
	virtual int Layout_GetType() const override { return Layout_NodeType; }

protected:
	virtual UIControl* CreateRootControl(UIMain* uiMain) override;
	virtual bool Container_Is() override { return true; }
	virtual UIContainer::Setup* Container_CreateSetup(UIMain* uiMain) override;
	virtual void Container_AddChild(UIMain* uiMain, UIContainer::Setup* setup, LayoutNode* childNode, UIControl* childRoot) override;
	virtual void Container_Apply(UIMain* uiMain, UIContainer* rootControl, UIContainer::Setup* setup) override;

private:
	EOrientation mOrientation = EOrientation::Vertical;
	int mSpacing = 0;
};
