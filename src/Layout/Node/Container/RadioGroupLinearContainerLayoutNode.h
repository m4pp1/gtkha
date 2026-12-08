#pragma once
#include "common.h"
#include "Layout/Node/Container/LinearContainerLayoutNode.h"
#include <mutex>

class RadioGroupLinearContainerLayoutNode : public LinearContainerLayoutNode
{
public:
	static void Static_LayoutLoad(const HNode* hNode, LinearContainerLayoutNode* lNode, const LayoutNodeInitData& init);

	RadioGroupLinearContainerLayoutNode() : LinearContainerLayoutNode() {}
	~RadioGroupLinearContainerLayoutNode();
	virtual bool Load(const HNode* hNode, const LayoutNodeInitData& init) override;

	static constexpr int Layout_NodeType = 'LGRP';
	virtual int Layout_GetType() const override { return Layout_NodeType; }

	std::recursive_mutex& GetLockMutex() { return mDataMutex; }
	void ModifyLockCount(int delta) { mLockCount += delta; }

protected:
	// Refreshable
	virtual void RefreshStarted() { }
	virtual void Worker_Refresh() override final;
	virtual void RefreshComplete(Device* sourceDevice, bool applyResults) { }

private:
	std::string mGetCmd;
	bool mDebug = false;

	int mLockCount = 0;
	std::recursive_mutex mDataMutex;
};
