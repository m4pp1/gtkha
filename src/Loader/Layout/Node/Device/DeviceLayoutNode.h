#pragma once
#include "common.h"
#include "Loader/Layout/Node/LayoutNode.h"

class  Device;
class  LiveDevice;

class DeviceLayoutNode : public LayoutNode
{
public:
	DeviceLayoutNode() : LayoutNode() {}
	~DeviceLayoutNode();

	virtual bool Load(const HNode* hNode, const InitData& init) override;

	static constexpr int Layout_NodeType = 'DEVI';
	virtual int Layout_GetType() const override { return Layout_NodeType; }

protected:
	virtual UIControl* CreateRootControl(UIMain* uiMain) override;
	virtual bool CreateControls(UIMain* uiMain, std::vector<UIControl*>& outControls) override;
	virtual void PostAttach() override;

private:
	Device* mDevice = nullptr;
	LiveDevice* mLiveDevice = nullptr;
	static int gBadID;
};
