#pragma once
#include "Device/BaseClasses/DeviceUI.h"
#include "Device/Derived/Basic/BasicDevice.h" // BasicDevice::mEnabled etc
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
