#pragma once
#include "Device/BaseClasses/DeviceUI.h"
#include "Device/Derived/Sources/BasicDevice.h" // BasicDevice::mEnabled etc
#include "Device/DeviceMessage.h"

// It's not strictly necessary for Source to use BasicDeviceUI, nor for BasicDeviceUI to be used by a Source, but that generally is the case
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
