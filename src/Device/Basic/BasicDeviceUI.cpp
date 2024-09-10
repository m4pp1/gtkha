#include "Device/Basic/BasicDeviceUI.h"
#include "Property/PropertyBinding.h"

BasicDeviceUI::BasicDeviceUI(Device* device)
	: DeviceUI(device)
{
	//assert(defs.size()); // (generally) check Static_InitGlobalDefs() called
}

void BasicDeviceUI::CreateUIControls(UIFactory* factory, UIState& uiState)
{
	mButton = factory->CreateToggleButton();
	mSlider = factory->CreateSlider();

	uiState.mControls.push_back(mButton);
	uiState.mControls.push_back(mSlider);

	#ifdef USE_BINDING
	BasicDevice* basicDevice = (BasicDevice*)mDevice;
	PropertyBinding::Bind(basicDevice, &basicDevice->mName,    mButton, &mButton->mLabel,   false);
	PropertyBinding::Bind(basicDevice, &basicDevice->mEnabled, mButton, &mButton->mPressed, USE_BINDING_BIDIRECTIONAL);
	PropertyBinding::Bind(basicDevice, &basicDevice->mValue,   mSlider, &mSlider->mValue,   USE_BINDING_BIDIRECTIONAL);
	#endif
}

void BasicDeviceUI::GetUIState(UIState& uiState) const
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

void BasicDeviceUI::UIStateChanged(UIControl* control, UIState& uiState, DeviceMessage& message)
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

void BasicDeviceUI::LogDescription() const
{
	BasicDevice* basicDevice = (BasicDevice*)mDevice;
	printf("%d iniID:%s/sourceID:%s/pretty:%s: %d %.02f\n", 
		mDevice->mIDInt, mDevice->mIniID.c_str(), mDevice->mSourceID.c_str(), mDevice->mName.mText, 
		basicDevice->mEnabled.mValue,
		basicDevice->mValue.mValue);
}
