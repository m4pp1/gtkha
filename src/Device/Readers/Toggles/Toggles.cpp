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
	uiState.mControls.resize((int)EControlID::Num);
	uiState.mControls[(int)EControlID::Button] = new UIToggleButton;
}

void ToggleDevice::GetUIState(UIState& uiState) const
{
	// read properties
	bool deviceEnabled = mPropertyData[(int)EPropID::Enabled].GetBool();

	// update ui
	UIToggleButton& uiButton = uiState.ToggleButton((int)EControlID::Button);
	uiButton.mVisible = true;
	uiButton.mEnabled = mValid;
	uiButton.mPressed = deviceEnabled;
    uiButton.mLabel = mPrettyName;
}

void ToggleDevice::UIStateChanged(int propID, UIState& uiState, DeviceMessage& message)
{
	assert((EPropID)propID == EPropID::Enabled);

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
    mDefs.resize((int)ToggleDevice::EPropID::Num);
    mDefs[(int)ToggleDevice::EPropID::Enabled] = DevicePropertyDef("enabled", DevicePropertyDef::EType::Bool);
    mDefs[(int)ToggleDevice::EPropID::Check]   = DevicePropertyDef("check",   DevicePropertyDef::EType::String);
    mDefs[(int)ToggleDevice::EPropID::Enable]  = DevicePropertyDef("enable",  DevicePropertyDef::EType::String);
    mDefs[(int)ToggleDevice::EPropID::Disable] = DevicePropertyDef("disable", DevicePropertyDef::EType::String);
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
		toggleDevice->Property((int)ToggleDevice::EPropID::Check).SetString(check);
		toggleDevice->mPropertyData[(int)ToggleDevice::EPropID::Enable].SetString(enable);
		toggleDevice->mPropertyData[(int)ToggleDevice::EPropID::Disable].SetString(disable);
		toggleDevice->mPage = Page::Static_Find(page);
		
		return true;
	}

	return false;

}

void Toggles::Worker_UpdateState(Device* device)
{
	ToggleDevice* toggleDevice = (ToggleDevice*)device;
	std::string cmd = toggleDevice->mPropertyData[(int)ToggleDevice::EPropID::Check].GetString();

	if (TogglesNoisy == false)
		cmd += " > /dev/null";

	int ret = system(cmd.c_str());
	// grep -c returning a count of 0 returns error code 1, non-zero returns a code of 0
	// ie. the opposite of what you'd expect, so the test should be ==0, rather than !=0
	bool enabled = (ret == 0);

	if (TogglesNoisy)
		printf("Toggles: refresh: %s returned %d (%s)\n", cmd.c_str(), ret, enabled ? "on" : "off");

	toggleDevice->Property((int)ToggleDevice::EPropID::Enabled).SetBool(enabled);
}

bool Toggles::Worker_HandleMessage(std::shared_ptr<Message> message, WorkerData& workerData)
{
	DeviceMessage& deviceMessage = (DeviceMessage&)*message.get();

	const ToggleDevice::EPropID propID = (ToggleDevice::EPropID)deviceMessage.mChangedPropID;
	assert(propID == ToggleDevice::EPropID::Enabled);

	ToggleDevice* toggleDevice = (ToggleDevice*)deviceMessage.mDevice;
	bool pressed = toggleDevice->Property((int)ToggleDevice::EPropID::Enabled).GetBool();

	ToggleDevice::EPropID cmdProp = pressed ? ToggleDevice::EPropID::Enable : ToggleDevice::EPropID::Disable;
	std::string cmd = toggleDevice->mPropertyData[(int)cmdProp].GetString();

	if (TogglesNoisy == false)
		cmd += " > /dev/null";

	int ret = system(cmd.c_str());

	if (TogglesNoisy)
		printf("Toggles: click: %s returned %d\n", cmd.c_str(), ret);

	// note: we'll leave the button state in the 'new' state and assume it worked
	// rather than Refresh()ing now

	return true; // TODO: return value isn't actually used, either remove it or use it for something (eg. requeue message)
}
