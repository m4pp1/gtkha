#pragma once
#include "common.h"
#include "Loader/Layout/Node/LayoutNode.h"

class ContainerLayoutNode : public LayoutNode
{
public:
	ContainerLayoutNode() : LayoutNode() {}

	static bool Static_CreateChild(const HNode* hNodeChild, LayoutNode* lNode, const LayoutNodeInitData& init, bool supportControls, LayoutNode** outControl);

protected:
	virtual bool Container_Is() override { return true; }
};
