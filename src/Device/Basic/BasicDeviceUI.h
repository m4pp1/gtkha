#pragma once
#include "Device/Base/DeviceUI.h"
#include "Device/Basic/BasicDevice.h" // BasicDevice::mEnabled etc
#include "Device/Message/DeviceMessage.h"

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
