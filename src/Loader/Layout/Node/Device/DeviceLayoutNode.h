#pragma once
#include "common.h"
#include "Loader/Layout/Node/LayoutNode.h"

class  Device;
class  LiveDevice;

class DeviceLayoutNode : public LayoutNode
{
public:
	static void Static_LayoutLoad(const HNode* hNode, DeviceLayoutNode* lNode, const LayoutNode::InitData& init);

	DeviceLayoutNode(const HNode* hNode, const InitData& init);
	~DeviceLayoutNode();

	virtual bool IsValid() const override;
	virtual UIControl* CreateRootControl(UIMain* uiMain) override;
	virtual bool CreateControls(UIMain* uiMain, std::vector<UIControl*>& outControls) override;
	virtual void PostAttach() override;

	static constexpr int Layout_NodeType = 'DEVI';
	virtual int Layout_GetType() const override { return Layout_NodeType; }

private:
	Device* mDevice = nullptr;
	LiveDevice* mLiveDevice = nullptr;
	static int gBadID;
};
