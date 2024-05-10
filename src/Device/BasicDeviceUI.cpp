#include "Device/BasicDeviceUI.h"

BasicDeviceUI::BasicDeviceUI(Device* device)
    : DeviceUI(device)
{
    //assert(defs.size()); // (generally) check Static_InitGlobalDefs() called
}

void BasicDeviceUI::CreateUIControls(UIFactory* factory, UIState& uiState)
{
    uiState.mControls.resize(Ctrl_Num);
    uiState.mControls[Ctrl_Button] = factory->CreateToggleButton();
    uiState.mControls[Ctrl_Slider] = factory->CreateSlider();
}

void BasicDeviceUI::GetUIState(UIState& uiState) const
{
    // property read
    bool deviceEnabled = Property(BasicDeviceFactory::Prop_Enabled).GetBool();
    float value        = Property(BasicDeviceFactory::Prop_Value).GetFloat();

    UIToggleButton& uiButton = uiState.ToggleButton(Ctrl_Button);
    UISlider& uiSlider = GetUIValueSlider(uiState);

    // set a sensible default, so the caller doesn't need to do that first.
    // by initializing it in the base class, derived types have the opportunity of adding suffixes etc
    // ultiamtely: the first Button or Label (should that become a thing) should be auto-initialized instead
    uiButton.mLabel.SetString(mDevice->mPrettyName);

    // default property apply
    uiButton.mPressed.SetBool(deviceEnabled);
    uiSlider.mValue.SetFloat(value);
}

void BasicDeviceUI::UIStateChanged(int controlID, UIState& uiState, DeviceMessage& message)
{
    switch(controlID)
    {
    case Ctrl_Button:
        {
            // read ui
            bool pressed = GetUIEnabledButton(uiState).mPressed.GetBool();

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
            float value = GetUIValueSlider(uiState).mValue.GetFloat();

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

void BasicDeviceUI::LogDescription() const
{
    printf("%d iniID:%s/sourceID:%s/pretty:%s: %d %.02f\n", 
        mDevice->mIDInt, mDevice->mIniID.c_str(), mDevice->mSourceID.c_str(), mDevice->mPrettyName.c_str(), 
        mDevice->Property(BasicDeviceFactory::Prop_Enabled).GetBool(),
        mDevice->Property(BasicDeviceFactory::Prop_Value).GetFloat());
}
