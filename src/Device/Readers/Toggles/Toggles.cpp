#include "Device/Readers/Toggles/Toggles.h"
#include "Device/DeviceMessage.h"
#include "Device/Page.h"
#include "Device/UIState.h"
#include <stdlib.h>

//
//
//

const bool TogglesNoisy = false;

//
//
//

void ToggleDevice::CreateUIControls(UIState& uiState)
{
	uiState.mControls.resize(Toggles::Ctrl_Num);
	uiState.mControls[Toggles::Ctrl_Button] = new UIToggleButton;
}

void ToggleDevice::GetUIState(UIState& uiState) const
{
	// read properties
	bool deviceEnabled = Property(Toggles::Prop_Enabled).GetBool();

	// update ui
	UIToggleButton& uiButton = uiState.ToggleButton(Toggles::Ctrl_Button);
	uiButton.mVisible = true;
	uiButton.mEnabled = mValid;
	uiButton.mPressed = deviceEnabled;
    uiButton.mLabel = mPrettyName;
}

void ToggleDevice::UIStateChanged(int propID, UIState& uiState, DeviceMessage& message)
{
	assert(propID == Toggles::Prop_Enabled);

	// read ui
	bool pressed = uiState.ToggleButton(propID).mPressed;

	// update other ui elements

	// update device property
	Property(propID).SetBool(pressed);
}

//
//
//

Toggles::Toggles()
	: Reader("toggle")
{
    mDefs.resize(Prop_Num);
    mDefs[Prop_Enabled]    = DevicePropertyDef("enabled",    DevicePropertyDef::EType::Bool);
    mDefs[Prop_CheckCmd]   = DevicePropertyDef("checkCmd",   DevicePropertyDef::EType::String);
    mDefs[Prop_EnableCmd]  = DevicePropertyDef("enableCmd",  DevicePropertyDef::EType::String);
    mDefs[Prop_DisableCmd] = DevicePropertyDef("disableCmd", DevicePropertyDef::EType::String);
}

bool Toggles::Read(const ConfigFile::Section& section, Device* device)
{
	const char* label = section.GetValue("label");
	const char* check = section.GetValue("check");
	const char* enable = section.GetValue("enable");
	const char* disable = section.GetValue("disable");
	const char* page = section.GetValue("page");

	if (label && check && enable && disable)
	{
		ToggleDevice* toggleDevice = (ToggleDevice*)device;

		// note: by storing 'check' in a property, it will be auto-copied during RefreshFrom(), ready to be used in Worker_Execute()

		toggleDevice->mIniID = label;
		toggleDevice->Property(Prop_CheckCmd  ).SetString(check);
		toggleDevice->Property(Prop_EnableCmd ).SetString(enable);
		toggleDevice->Property(Prop_DisableCmd).SetString(disable);
		toggleDevice->mPage = Page::Static_Find(page);
		
		return true;
	}

	return false;

}

void Toggles::Worker_UpdateState(Device* device)
{
	ToggleDevice* toggleDevice = (ToggleDevice*)device;
	std::string cmd = toggleDevice->mPropertyData[Prop_CheckCmd].GetString();

	if (TogglesNoisy == false)
		cmd += " > /dev/null";

	int ret = system(cmd.c_str());
	// grep -c returning a count of 0 returns error code 1, non-zero returns a code of 0
	// ie. the opposite of what you'd expect, so the test should be ==0, rather than !=0
	bool enabled = (ret == 0);

	if (TogglesNoisy)
		printf("Toggles: refresh: %s returned %d (%s)\n", cmd.c_str(), ret, enabled ? "on" : "off");

	toggleDevice->Property(Prop_Enabled).SetBool(enabled);
}

bool Toggles::Worker_HandleMessage(std::shared_ptr<Message> message, WorkerData& workerData)
{
	DeviceMessage& deviceMessage = (DeviceMessage&)*message.get();

	int propID = deviceMessage.mChangedPropID;
	assert(propID == Prop_Enabled);

	ToggleDevice* toggleDevice = (ToggleDevice*)deviceMessage.mDevice;
	bool pressed = toggleDevice->Property(propID).GetBool();

	int cmdProp = pressed ? Prop_EnableCmd : Prop_DisableCmd;
	std::string cmd = toggleDevice->mPropertyData[cmdProp].GetString();

	if (TogglesNoisy == false)
		cmd += " > /dev/null";

	int ret = system(cmd.c_str());

	if (TogglesNoisy)
		printf("Toggles: click: %s returned %d\n", cmd.c_str(), ret);

	// note: we'll leave the button state in the 'new' state and assume it worked
	// rather than Refresh()ing now

	return true; // TODO: return value isn't actually used, either remove it or use it for something (eg. requeue message)
}
