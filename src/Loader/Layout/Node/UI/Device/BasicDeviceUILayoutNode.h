// Devices which derive BasicDevice have a minimal ui requirement 
// (button/slider ui node which reads data from a {Source,Device} pair)
// so we can implement the controls ourselves directly,
// without the need to abstract DeviceUI too

#pragma once
#include "Loader/Layout/Node/UI/UILayoutNode.h"
#include "Device/Refreshable.h"

struct DeviceMessage;

class BasicDeviceUILayoutNode : public UILayoutNode, public Refreshable
{
public:
	// static
	static const char* Static_GetNodeName() { return "uidevice"; }

	// Reflectable
	virtual THash GetType() const override { return 'LDEV'; }
	virtual void Reflect(Reflectable::Data& data) const override
	{
	}

	// UILayoutNode
	BasicDeviceUILayoutNode();
	~BasicDeviceUILayoutNode();

	virtual bool Load(const HNode* hNode, const LayoutNodeInitData& init) override;
	virtual void InternalCreateControls(UIFactory* uiFactory) override;

	virtual void RefreshStarted() override {}
	virtual void RefreshComplete(Device* sourceDevice, bool applyResults) override;

	virtual void UIEvent(UIControl* control, UINodeMessage& outMessage) override;

private:
	void ModifyDeviceMessage(DeviceMessage& message);
	void Refreshed();

	// properties (none: we use ones from Device)

	// controls
	UIToggleButton* mButton;
	UISlider*       mSlider;

	// other
	Device* mDevice = nullptr;
};
