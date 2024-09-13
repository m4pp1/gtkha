#include "Device/Readers/Toggles/Toggles.h"
#include "Device/DeviceMessage.h"
#include "Util/ParseText.h"
#include "Util/Exec.h"

//
//
//

const bool TogglesNoisy = false;

//
// most of this class, at least, is very similar to Buttons
//

void ToggleDeviceUI::CreateUIControls(UIFactory* factory, UIState& uiState)
{
	ToggleDevice* toggleDevice = (ToggleDevice*)mDevice;

	mButton = factory->CreateToggleButton();
	uiState.mControls.push_back(mButton);

    #ifdef USE_BINDING
	PropertyBinding::Bind(toggleDevice, &toggleDevice->mName,    mButton, &mButton->mLabel,   false);
	PropertyBinding::Bind(toggleDevice, &toggleDevice->mEnabled, mButton, &mButton->mPressed, USE_BINDING_BIDIRECTIONAL);
	#endif
	// potentially we could handle this generically, eg. in Readers base, if we add a virtual UIControl* GetMainControl() = 0;
	if (toggleDevice->mSizeX.Get() != UIControl::Auto) mButton->mSizeX = toggleDevice->mSizeX.Get();
	if (toggleDevice->mSizeY.Get() != UIControl::Auto) mButton->mSizeY = toggleDevice->mSizeY.Get();
}

void ToggleDeviceUI::GetUIState(UIState& uiState) const
{
	#ifdef USE_BINDING
	#else
	// read properties
	bool deviceEnabled = Property(Toggles::Prop_Enabled).GetBool();

	// update ui
	UIToggleButton& uiButton = uiState.ToggleButton(Toggles::Ctrl_Button);
	uiButton.mPressed.SetBool(deviceEnabled);
	uiButton.mLabel.SetString(Property(DeviceFactory::Prop_Name).GetString());
	#endif
}

void ToggleDeviceUI::UIStateChanged(UIControl* control, UIState& uiState, DeviceMessage& message)
{
	ToggleDevice* toggleDevice = (ToggleDevice*)mDevice;
	assert(control == mButton);

	#ifdef USE_BINDING
	message.mChangedProperty = &toggleDevice->mEnabled;
	#else
	// read ui
	bool pressed = uiState.ToggleButton(controlID).mPressed.GetBool();

	// update other ui elements

	// update device property
	int propID = Toggles::Prop_Enabled;
	Property(propID).SetBool(pressed);

	// setup message
	message.mChangedPropID = propID;
	#endif
}

//
//
//

Toggles::Toggles()
	: Reader("toggle")
{
}

bool Toggles::Read(const HNode& deviceNode, Device* device)
{
	#ifdef READER_SERIALIZE_PROPERTIES
	return true;
	#else
	const char* label = deviceNode.GetValue("label");
	const char* check = deviceNode.GetValue("checkCmd");
	const char* enable = deviceNode.GetValue("enableCmd");
	const char* disable = deviceNode.GetValue("disableCmd");

	if (label && check && enable && disable)
	{
		// note: by storing 'check' in a property, it will be auto-copied during RefreshFrom(), ready to be used in Worker_Execute()

		device->Property(Prop_Name      ).SetString(label); // note: missing ParseText()
		device->Property(Prop_CheckCmd  ).SetString(check);
		device->Property(Prop_EnableCmd ).SetString(enable);
		device->Property(Prop_DisableCmd).SetString(disable);
		
		return true;
	}
    else assert(false);

	return false;
	#endif
}

void Toggles::Worker_UpdateState(Device* device)
{
	ToggleDevice* toggleDevice = (ToggleDevice*)device;
	std::string cmd = toggleDevice->mCheckCmd.Get();

	int ret = Exec::Run(cmd.c_str(), !TogglesNoisy);
	// grep -c returning a count of 0 returns error code 1, non-zero returns a code of 0
	// ie. the opposite of what you'd expect, so the test should be ==0, rather than !=0
	bool enabled = (ret == 0);

	if (TogglesNoisy)
		printf("Toggles: refresh: %s returned %d (%s)\n", cmd.c_str(), ret, enabled ? "on" : "off");

	toggleDevice->mEnabled = enabled;
}

bool Toggles::Worker_HandleDeviceMessage(DeviceMessage& deviceMessage, DeviceMessageWorkerData& deviceWorkerData, float& outRequeueDelay)
{
	ToggleDevice* toggleDevice = (ToggleDevice*)deviceMessage.mDevice;
	assert(deviceMessage.mChangedProperty == &toggleDevice->mEnabled);

	bool pressed = toggleDevice->mEnabled.Get();
	const char* cmd = pressed ? toggleDevice->mEnableCmd.Get() : toggleDevice->mDisableCmd.Get();

	int ret = Exec::Run(cmd, !TogglesNoisy);

	if (TogglesNoisy)
		printf("Toggles: click: %s returned %d\n", cmd, ret);

	// note: we'll leave the button state in the 'new' state and assume it worked
	// rather than Refresh()ing now

	return true;
}
