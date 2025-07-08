#include "Device/Derived/Sources/BasicDeviceUI.h"
#include "Property/PropertyBinding.h"

BasicDeviceUI::BasicDeviceUI(Device* device, UIFactory* uiFactory)
	: DeviceUI(device, uiFactory)
{
	//assert(defs.size()); // (generally) check Static_InitGlobalDefs() called

	mButton = uiFactory->CreateToggleButton();
	mSlider = uiFactory->CreateSlider();
	mSlider->mParentFill = true;

	#ifdef USE_BINDING
	BasicDevice* basicDevice = (BasicDevice*)mDevice;
	PropertyBinding::Bind(basicDevice, &basicDevice->mName,    mButton, &mButton->mLabel,   false);
	PropertyBinding::Bind(basicDevice, &basicDevice->mEnabled, mButton, &mButton->mPressed, USE_BINDING_BIDIRECTIONAL);
	PropertyBinding::Bind(basicDevice, &basicDevice->mValue,   mSlider, &mSlider->mValue,   USE_BINDING_BIDIRECTIONAL);
	#endif
}

void BasicDeviceUI::CopyDeviceStateToUIControls() const
{
	#ifdef USE_BINDING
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

void BasicDeviceUI::UIControlStateChangedUpdateDevice(UIControl* control, DeviceMessage& message)
{
	BasicDevice* basicDevice = (BasicDevice*)mDevice;

	if (control == mButton)
	{
		{
			#ifdef USE_BINDING_BIDIRECTIONAL
			//message.mChangedPropID = BasicDeviceFactory::Prop_Enabled;
			message.mChangedProperty = &basicDevice->mEnabled;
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
	}
	else if (control == mSlider)
	{
		{
			#ifdef USE_BINDING_BIDIRECTIONAL
			//message.mChangedPropID = BasicDeviceFactory::Prop_Value;
			message.mChangedProperty = &basicDevice->mValue;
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
	}
	else assert(false);
}
