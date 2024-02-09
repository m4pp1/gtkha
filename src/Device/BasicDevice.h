#pragma once
#include "Device/Device.h"
#include "Device/UIState.h"

struct BasicDevice : Device
{
    // i think these should move to something like a DeviceFactory, but for now, we'll just stop them being an enum, as it's annoying to deal with
    static constexpr int Prop_Enabled = 0;
    static constexpr int Prop_Value   = 1;
    static constexpr int Prop_Num     = 2;

    static constexpr int Ctrl_Button = 0;
    static constexpr int Ctrl_Slider = 1;
    static constexpr int Ctrl_Num    = 2;

    static TDevicePropertyDefArray gDefs;
    static void Static_InitGlobalDefs();

	BasicDevice(DeviceFactory* owner, const TDevicePropertyDefArray& defs)
        : Device(owner, defs)
	{
        assert(defs.size()); // (generally) check Static_InitGlobalDefs() called
	}

	virtual void CreateUIControls(UIState& uiState) override
    {
        uiState.mControls.resize(Ctrl_Num);
        uiState.mControls[Ctrl_Button] = new UIToggleButton;
        uiState.mControls[Ctrl_Slider] = new UISlider;
    }

    virtual void GetUIState(UIState& uiState) const override
    {
        UIButton& uiButton = uiState.Button(Ctrl_Button);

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
            Property(Prop_Enabled).GetBool(),
            Property(Prop_Value).GetFloat());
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
