#pragma once
#include "common.h"
#include "Loader/Layout/Node/LayoutNode.h"

class SeparatorLayoutNode : public LayoutNode
{
public:
	static void Static_LayoutLoad(const HNode* hNode, struct SeparatorLayoutNode* lNode, const LayoutNode::InitData& init);

	SeparatorLayoutNode() : LayoutNode() {}

	static constexpr int Layout_NodeType = 'SEPA';
	virtual int Layout_GetType() const override { return Layout_NodeType; }

	virtual bool Load(const HNode* hNode, const InitData& init) override;

protected:
	virtual UIControl* CreateRootControl(UIMain* uiMain) override;

private:
	EOrientation mOrient;
};
