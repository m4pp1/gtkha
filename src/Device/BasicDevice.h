#pragma once
#include "Device/Device.h"
#include "Device/UIState.h"

struct BasicDevice : Device
{
	enum class EPropID
	{
		Enabled,
		Value,
		Num,
	};

    enum class EControlID
    {
        Button,
        Slider,
        Num
    };

    static TDevicePropertyDefArray gDefs;
    static void Static_InitGlobalDefs();

	BasicDevice(DeviceFactory* owner, const TDevicePropertyDefArray& defs)
        : Device(owner, defs)
	{
        assert(defs.size()); // (generally) check Static_InitGlobalDefs() called
	}

	virtual void CreateUIControls(UIState& uiState) override
    {
        uiState.mControls.resize((int)EControlID::Num);
        uiState.mControls[(int)EControlID::Button] = new UIToggleButton;
        uiState.mControls[(int)EControlID::Slider] = new UISlider;
    }

    virtual void GetUIState(UIState& uiState) const override
    {
        UIButton& uiButton = uiState.Button((int)BasicDevice::EControlID::Button);

        uiButton.mVisible = true;
        uiButton.mEnabled = mValid;

        // set a sensible default, so the caller doesn't need to do that first.
        // by initializing it in the base class, derived types have the opportunity of adding suffixes etc
        // ultiamtely: the first Button or Label (should that become a thing) should be auto-initialized instead
        uiButton.mLabel = mPrettyName;
    }

	virtual void LogDescription() const override
    {
        printf("%d iniID:%s/sourceID:%s/pretty:%s: %d %.02f\n", 
            mIDInt, mIniID.c_str(), mSourceID.c_str(), mPrettyName.c_str(), 
            Property(EPropID::Enabled).GetBool(),
            Property(EPropID::Value).GetFloat());
    }

    // helpers to convert enum to int
	const DevicePropertyData& Property(EPropID propID) const { return Device::Property((int)propID); }
	DevicePropertyData& Property(EPropID propID) { return Device::Property((int)propID); }

    // conceptually 'protected:' methods
    UIToggleButton& GetUIEnabledButton(UIState& uiState) const
    {
        UIControl* control = uiState.mControls[(int)EControlID::Button];
        return ToToggleButton(*control);
    }
    UISlider& GetUIValueSlider(UIState& uiState) const
    {
        UIControl* control = uiState.mControls[(int)EControlID::Slider];
        return ToSlider(*control);
    }
};
