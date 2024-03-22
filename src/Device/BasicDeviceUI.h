#pragma once
#include "Device/DeviceUI.h"
#include "Device/BasicDeviceFactory.h" // Prop_Enabled etc
#include "Device/DeviceMessage.h"

class BasicDeviceUI : public DeviceUI
{
public:
	// elsewhere we store the ControlIDs in the Factory, but this isn't necessary (the properties do need to go there though)
	static constexpr int Ctrl_Button = 0;
	static constexpr int Ctrl_Slider = 1;
	static constexpr int Ctrl_Num    = 2;

	BasicDeviceUI(Device* device)
		: DeviceUI(device)
	{
		//assert(defs.size()); // (generally) check Static_InitGlobalDefs() called
	}

	virtual void CreateUIControls(UIFactory* factory, UIState& uiState) override
	{
		uiState.mControls.resize(Ctrl_Num);
		uiState.mControls[Ctrl_Button] = factory->CreateToggleButton();
		uiState.mControls[Ctrl_Slider] = factory->CreateSlider();
	}

	virtual void GetUIState(UIState& uiState) const override
	{
		// property read
		bool deviceEnabled = Property(BasicDeviceFactory::Prop_Enabled).GetBool();
		float value        = Property(BasicDeviceFactory::Prop_Value).GetFloat();

		UIToggleButton& uiButton = uiState.ToggleButton(Ctrl_Button);
		UISlider& uiSlider = GetUIValueSlider(uiState);

		uiButton.mVisible = true;
		uiSlider.mVisible = true;

		uiButton.mEnabled = mDevice->mValid;
		uiSlider.mEnabled = mDevice->mValid;

		// set a sensible default, so the caller doesn't need to do that first.
		// by initializing it in the base class, derived types have the opportunity of adding suffixes etc
		// ultiamtely: the first Button or Label (should that become a thing) should be auto-initialized instead
		uiButton.mLabel = mDevice->mPrettyName;

		// default property apply
		uiButton.mPressed = deviceEnabled;
		uiSlider.mValue = value;
	}

	virtual void UIStateChanged(int controlID, UIState& uiState, DeviceMessage& message) override
	{
		switch(controlID)
		{
		case Ctrl_Button:
			{
				// read ui
				bool pressed = GetUIEnabledButton(uiState).mPressed;

				// update other ui elements

				// update device property
				int propID = BasicDeviceFactory::Prop_Enabled;
				Property(propID).SetBool(pressed);

				// setup message
				message.mChangedPropID = propID;
			}
			break;

		case Ctrl_Slider:
			{
				// read ui
				float value = GetUIValueSlider(uiState).mValue;

				// update other ui elements

				// update device property
				int propID = BasicDeviceFactory::Prop_Value;
				Property(propID).SetFloat(value);

				// setup message
				message.mChangedPropID = propID;
			}
			break;
		}
	}

	virtual void LogDescription() const override
	{
		printf("%d iniID:%s/sourceID:%s/pretty:%s: %d %.02f\n", 
			mDevice->mIDInt, mDevice->mIniID.c_str(), mDevice->mSourceID.c_str(), mDevice->mPrettyName.c_str(), 
			mDevice->Property(BasicDeviceFactory::Prop_Enabled).GetBool(),
			mDevice->Property(BasicDeviceFactory::Prop_Value).GetFloat());
	}

	// conceptually 'protected:' methods
	UIToggleButton& GetUIEnabledButton(UIState& uiState) const
	{
		return uiState.ToggleButton(Ctrl_Button);
	}
	UISlider& GetUIValueSlider(UIState& uiState) const
	{
		return uiState.Slider(Ctrl_Slider);
	}
};
