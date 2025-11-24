#pragma once
#include "common.h"
#include "Loader/Layout/Node/Container/LinearContainerLayoutNode.h"

class RadioGroupLinearContainerLayoutNode : public LinearContainerLayoutNode
{
public:
	static void Static_LayoutLoad(const HNode* hNode, LinearContainerLayoutNode* lNode, const LayoutNodeInitData& init);

	RadioGroupLinearContainerLayoutNode() : LinearContainerLayoutNode() {}
	~RadioGroupLinearContainerLayoutNode();
	virtual bool Load(const HNode* hNode, const LayoutNodeInitData& init) override;

	static constexpr int Layout_NodeType = 'LGRP';
	virtual int Layout_GetType() const override { return Layout_NodeType; }

protected:
	// Refreshable
	virtual void RefreshStarted() { }
	virtual void Worker_Refresh() override final;
	virtual void RefreshComplete(Device* sourceDevice, bool applyResults) { }

private:
	std::string mGetCmd;
};
