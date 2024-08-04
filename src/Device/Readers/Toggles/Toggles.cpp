#include "Device/Readers/Toggles/Toggles.h"
#include "Device/DeviceMessage.h"
#include "Util/ParseText.h"
#include "Util/Exec.h"

//
//
//

const bool TogglesNoisy = false;

//
//
//

void ToggleDeviceUI::CreateUIControls(UIFactory* factory, UIState& uiState)
{
	UIToggleButton* button = factory->CreateToggleButton();

	uiState.mControls.resize(Toggles::Ctrl_Num);
	uiState.mControls[Toggles::Ctrl_Button] = button;

    #ifdef USE_BINDING
    BindDeviceProperty(DeviceFactory::Prop_Name,    &button->mLabel,   false);
    BindDeviceProperty(Toggles::Prop_Enabled,       &button->mPressed, USE_BINDING_BIDIRECTIONAL);
	#endif
	// see comment in ButtonDeviceUI::CreateUIControls()
	CopyAssignedDeviceProperty(DeviceFactory::Prop_SizeX, &button->mSizeX);
	CopyAssignedDeviceProperty(DeviceFactory::Prop_SizeY, &button->mSizeY);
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

void ToggleDeviceUI::UIStateChanged(int controlID, UIState& uiState, DeviceMessage& message)
{
	assert(controlID == Toggles::Ctrl_Button);

    #ifdef USE_BINDING
	message.mChangedPropID = Toggles::Prop_Enabled;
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
	mDefs.resize(Prop_Num);
	mDefs[Prop_Enabled]    = PropertyDef("enabled",    false);
	mDefs[Prop_CheckCmd]   = PropertyDef("checkCmd",   "",   PropertyDef::Flag_Mandatory);
	mDefs[Prop_EnableCmd]  = PropertyDef("enableCmd",  "",   PropertyDef::Flag_Mandatory);
	mDefs[Prop_DisableCmd] = PropertyDef("disableCmd", "",   PropertyDef::Flag_Mandatory);
}

bool Toggles::Read(const LayoutReader& loader, Device* device)
{
	#ifdef READER_SERIALIZE_PROPERTIES
	return true;
	#else
	const char* label = loader.GetValue("label");
	const char* check = loader.GetValue("checkCmd");
	const char* enable = loader.GetValue("enableCmd");
	const char* disable = loader.GetValue("disableCmd");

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
	std::string cmd = device->mPropertyData[Prop_CheckCmd].GetString();

	int ret = Exec::Run(cmd.c_str(), !TogglesNoisy);
	// grep -c returning a count of 0 returns error code 1, non-zero returns a code of 0
	// ie. the opposite of what you'd expect, so the test should be ==0, rather than !=0
	bool enabled = (ret == 0);

	if (TogglesNoisy)
		printf("Toggles: refresh: %s returned %d (%s)\n", cmd.c_str(), ret, enabled ? "on" : "off");

	device->Property(Prop_Enabled).SetBool(enabled);
}

bool Toggles::Worker_HandleMessage(std::shared_ptr<Message> message, WorkerData& workerData)
{
	DeviceMessage& deviceMessage = (DeviceMessage&)*message.get();

	int propID = deviceMessage.mChangedPropID;
	assert(propID == Prop_Enabled);

	Device* toggleDevice = deviceMessage.mDevice;
	bool pressed = toggleDevice->Property(propID).GetBool();

	int cmdProp = pressed ? Prop_EnableCmd : Prop_DisableCmd;
	std::string cmd = toggleDevice->mPropertyData[cmdProp].GetString();

	int ret = Exec::Run(cmd.c_str(), !TogglesNoisy);

	if (TogglesNoisy)
		printf("Toggles: click: %s returned %d\n", cmd.c_str(), ret);

	// note: we'll leave the button state in the 'new' state and assume it worked
	// rather than Refresh()ing now

	return true; // TODO: return value isn't actually used, either remove it or use it for something (eg. requeue message)
}
