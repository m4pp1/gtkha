#include "Device/BasicDeviceUI.h"
#include "Property/PropertyBinding.h"

BasicDeviceUI::BasicDeviceUI(Device* device)
    : DeviceUI(device)
{
    //assert(defs.size()); // (generally) check Static_InitGlobalDefs() called
}

void BasicDeviceUI::CreateUIControls(UIFactory* factory, UIState& uiState)
{
    UIToggleButton* button = factory->CreateToggleButton();
    UISlider* slider = factory->CreateSlider();

    uiState.mControls.resize(Ctrl_Num);
    uiState.mControls[Ctrl_Button] = button;
    uiState.mControls[Ctrl_Slider] = slider;

    #ifdef USE_BINDING
    BindDeviceProperty(BasicDeviceFactory::Prop_Enabled, &button->mPressed, USE_BINDING_BIDIRECTIONAL);
    BindDeviceProperty(BasicDeviceFactory::Prop_Value,   &slider->mValue,   USE_BINDING_BIDIRECTIONAL);
    #endif
}

void BasicDeviceUI::GetUIState(UIState& uiState) const
{
    #ifdef USE_BINDING // label set here is not a great fit for bindings (tbh PrettyName isn't a property (yet!) anyway)
    // set a sensible default, so the caller doesn't need to do that first.
    // by initializing it in the base class, derived types have the opportunity of adding suffixes etc
    // ultiamtely: the first Button or Label (should that become a thing) should be auto-initialized instead
    uiState.ToggleButton(Ctrl_Button).mLabel.SetString(mDevice->Property(DeviceFactory::Prop_Name).GetString());
    #else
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
    #endif
}

void BasicDeviceUI::UIStateChanged(int controlID, UIState& uiState, DeviceMessage& message)
{
    switch(controlID)
    {
    case Ctrl_Button:
        {
            #ifdef USE_BINDING_BIDIRECTIONAL
            message.mChangedPropID = BasicDeviceFactory::Prop_Enabled;
            #else
            // read ui
            bool pressed = GetUIEnabledButton(uiState).mPressed.GetBool();

            // update other ui elements

            // update device property
            int propID = BasicDeviceFactory::Prop_Enabled;
            Property(propID).SetBool(pressed);

            // setup message
            message.mChangedPropID = propID;
            #endif
        }
        break;

    case Ctrl_Slider:
        {
            #ifdef USE_BINDING_BIDIRECTIONAL
            message.mChangedPropID = BasicDeviceFactory::Prop_Value;
            #else
            // read ui
            float value = GetUIValueSlider(uiState).mValue.GetFloat();

            // update other ui elements

            // update device property
            int propID = BasicDeviceFactory::Prop_Value;
            Property(propID).SetFloat(value);

            // setup message
            message.mChangedPropID = propID;
            #endif
        }
        break;
    }
}

void BasicDeviceUI::LogDescription() const
{
    printf("%d iniID:%s/sourceID:%s/pretty:%s: %d %.02f\n", 
        mDevice->mIDInt, mDevice->mIniID.c_str(), mDevice->mSourceID.c_str(), mDevice->Property(DeviceFactory::Prop_Name).GetString(), 
        mDevice->Property(BasicDeviceFactory::Prop_Enabled).GetBool(),
        mDevice->Property(BasicDeviceFactory::Prop_Value).GetFloat());
}
