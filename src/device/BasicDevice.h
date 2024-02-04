#pragma once
#include "device/Device.h"
#include "device/UIState.h"

struct BasicDevice : Device
{
	enum class EPropID
	{
		Enabled,
		Value,
		Num,
	};

	BasicDevice()
        : Device()
	{
		mProperties.resize((int)EPropID::Num);
		mProperties[(int)EPropID::Enabled] = DeviceProperty("enabled", DeviceProperty::EType::Bool);
		mProperties[(int)EPropID::Value] = DeviceProperty("value", DeviceProperty::EType::Float);
	}

    virtual void GetUIState(UIState& uiState) const override
    {
        UIButton& button = uiState.GetButton((int)BasicDevice::EPropID::Enabled);

        button.mVisible = true;
        button.mEnabled = mValid;

        // set a sensible default, so the caller doesn't need to do that first.
        // by initializing it in the base class, derived types have the opportunity of adding suffixes etc
        // ultiamtely: the first Button or Label (should that become a thing) should be auto-initialized instead
        button.mLabel = mPrettyName;
    }

	virtual void LogDescription() const override
    {
        printf("%d iniID:%s/sourceID:%s/pretty:%s: %d %.02f\n", 
            mIDInt, mIniID.c_str(), mSourceID.c_str(), mPrettyName.c_str(), 
            GetBoolProperty(BasicDevice::EPropID::Enabled),
            GetFloatProperty(BasicDevice::EPropID::Value));
    }

    // not sure how much these are helping, or if there's benefit moving them up to Device
	void SetBoolProperty(EPropID propID, bool value) { mProperties[(int)propID].SetBool(value); }
	bool GetBoolProperty(EPropID propID) const { return mProperties[(int)propID].GetBool(); }

	void SetFloatProperty(EPropID propID, float value) { mProperties[(int)propID].SetFloat(value); }
	float GetFloatProperty(EPropID propID) const { return mProperties[(int)propID].GetFloat(); }

    // conceptually 'protected:' methods
    UIButton& GetUIEnabledButton(UIState& uiState) const
    {
        UIControl* control = uiState.mControls[(int)EPropID::Enabled];
        return ToButton(*control);
    }
    UISlider& GetUIValueSlider(UIState& uiState) const
    {
        UIControl* control = uiState.mControls[(int)EPropID::Value];
        return ToSlider(*control);
    }
};
