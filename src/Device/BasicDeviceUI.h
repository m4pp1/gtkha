#pragma once
#include "Device/DeviceUI.h"
#include "Device/BasicDeviceFactory.h" // Prop_Enabled etc

class BasicDeviceUI : public DeviceUI
{
public:
    static constexpr int Ctrl_Button = 0;
    static constexpr int Ctrl_Slider = 1;
    static constexpr int Ctrl_Num    = 2;

	BasicDeviceUI(Device* device)
        : DeviceUI(device)
	{
        //assert(defs.size()); // (generally) check Static_InitGlobalDefs() called
	}

	virtual void CreateUIControls(UIState& uiState) override
    {
        uiState.mControls.resize(Ctrl_Num);
        uiState.mControls[Ctrl_Button] = new UIToggleButton;
        uiState.mControls[Ctrl_Slider] = new UISlider;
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

	virtual void UIStateChanged(int propID, UIState& uiState, DeviceMessage& message) override
    {
        switch(propID)
        {
        case BasicDeviceFactory::Prop_Enabled:
            {
                // read ui
                bool pressed = uiState.ToggleButton(propID).mPressed;

                // update other ui elements

                // update device property
                Property(propID).SetBool(pressed);
            }
            break;

        case BasicDeviceFactory::Prop_Value:
            {
                // read ui
                float value = uiState.Slider(propID).mValue;

                // update other ui elements

                // update device property
                Property(propID).SetFloat(value);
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
        UIControl* control = uiState.mControls[Ctrl_Button];
        return ToToggleButton(*control);
    }
    UISlider& GetUIValueSlider(UIState& uiState) const
    {
        UIControl* control = uiState.mControls[Ctrl_Slider];
        return ToSlider(*control);
    }
};
