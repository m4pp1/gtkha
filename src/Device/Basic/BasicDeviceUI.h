#pragma once
#include "Device/DeviceUI.h"
#include "Device/Basic/BasicDevice.h" // Prop_Enabled etc
#include "Device/DeviceMessage.h"

class BasicDeviceUI : public DeviceUI
{
public:
	BasicDeviceUI(Device* device, UIFactory* uiFactory);

	virtual void CopyDeviceStateToUIControls() const override;
	virtual void UIControlStateChangedUpdateDevice(UIControl* control, DeviceMessage& message) override;

protected:
	UIToggleButton* mButton;
	UISlider* mSlider;
};
