#include "Device/BasicDeviceUI.h"
#include "Property/PropertyBinding.h"

#define USE_BINDING
#define USE_BINDING_BIDIRECTIONAL true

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
    assert(mDevice);

    PropertyData* deviceEnabled = &mDevice->Property(BasicDeviceFactory::Prop_Enabled);
    PropertyData* buttonPressed = &button->mPressed;
    PropertyBinding::Bind(deviceEnabled, buttonPressed, USE_BINDING_BIDIRECTIONAL);

    PropertyData* deviceValue = &mDevice->Property(BasicDeviceFactory::Prop_Value);
    PropertyData* sliderValue = &slider->mValue;
    PropertyBinding::Bind(deviceValue, sliderValue, USE_BINDING_BIDIRECTIONAL);
    #endif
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
    #ifdef USE_BINDING    
    // already copied (we still needed the notify though)
    #else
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
            // read ui
            bool pressed = GetUIEnabledButton(uiState).mPressed.GetBool();

            // update other ui elements

            // update device property
            int propID = BasicDeviceFactory::Prop_Enabled;
            #ifdef USE_BINDING_BIDIRECTIONAL
            // already copied
            #else
            Property(propID).SetBool(pressed); // USE_BINDING note: this is called on the main thread
            #endif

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
            #ifdef USE_BINDING_BIDIRECTIONAL
            // already copied
            #else
            Property(propID).SetFloat(value);
            #endif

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
