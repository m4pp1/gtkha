#pragma once
#include "Device/DeviceUI.h"
#include "Device/Basic/BasicDevice.h" // Prop_Enabled etc
#include "Device/DeviceMessage.h"

class BasicDeviceUI : public DeviceUI
{
public:
#if 0
	// elsewhere we store the ControlIDs in the Factory, but this isn't necessary (the properties do need to go there though)
	static constexpr int Ctrl_Button = 0;
	static constexpr int Ctrl_Slider = 1;
	static constexpr int Ctrl_Num    = 2;
#endif

	BasicDeviceUI(Device* device);

	virtual void CreateUIControls(UIFactory* factory, UIState& uiState) override;
	virtual void GetUIState(UIState& uiState) const override;
	virtual void UIStateChanged(UIControl* control, UIState& uiState, DeviceMessage& message) override;
	virtual void LogDescription() const override;
#if 0
	// conceptually 'protected:' methods
	UIToggleButton& GetUIEnabledButton(UIState& uiState) const
	{
		return uiState.ToggleButton(Ctrl_Button);
	}
	UISlider& GetUIValueSlider(UIState& uiState) const
	{
		return uiState.Slider(Ctrl_Slider);
	}
#endif	
	UIToggleButton* mButton;
	UISlider* mSlider;
};
