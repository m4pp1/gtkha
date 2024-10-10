#pragma once
#include "Device/DeviceUI.h"
#include "Device/Basic/BasicDevice.h" // Prop_Enabled etc
#include "Device/DeviceMessage.h"

class BasicDeviceUI : public DeviceUI
{
public:
	BasicDeviceUI(Device* device);

	virtual void CreateUIControls(UIFactory* factory) override;
	virtual void GetUIState() const override;
	virtual void UIStateChanged(UIControl* control, DeviceMessage& message) override;
	virtual void LogDescription() const override;

protected:
	UIToggleButton* mButton;
	UISlider* mSlider;
};
