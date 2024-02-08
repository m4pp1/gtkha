#include "Device/Readers/Toggles/Toggles.h"
#include "Device/DeviceMessage.h"
#include "Device/Page.h"
#include <stdlib.h>

//
//
//

const bool TogglesNoisy = false;

//
//
//

void ToggleDevice::GetUIState(UIState& uiState) const
{
	BasicDevice::GetUIState(uiState);

	// read properties
	bool deviceEnabled = GetBoolProperty(EPropID::Enabled);

	// update ui
    UIButton& uiButton = GetUIEnabledButton(uiState);
    UISlider& uiSlider = GetUIValueSlider(uiState);

	uiButton.mPressed = deviceEnabled;

	uiSlider.mEnabled = false;
	uiSlider.mVisible = false;
	uiSlider.mValue = 0;
}

void ToggleDevice::EnabledClicked(int propID, UIState& uiState, DeviceMessage& message)
{
	// read ui
	bool pressed = GetUIEnabledButton(uiState).mPressed;

	// update device property
	SetBoolProperty(EPropID::Enabled, pressed); // TODO: should this be default behaviour?

	// payload will be queued in 'message', then run in Worker_Execute()
}

void ToggleDevice::ValueChanged(int propID, UIState& uiState, DeviceMessage& message)
{
	assert(false);
}

//
//
//

Toggles::Toggles()
	: Reader("toggle")
{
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

		toggleDevice->mIniID = label;
		toggleDevice->mCheck = check;
		toggleDevice->mEnable = enable;
		toggleDevice->mDisable = disable;
		toggleDevice->mPage = Page::Static_Find(page);
		
		return true;
	}

	return false;

}

void Toggles::Worker_UpdateState(Device* device)
{
	ToggleDevice* toggleDevice = (ToggleDevice*)device;
	std::string cmd = toggleDevice->mCheck;

	if (TogglesNoisy == false)
		cmd += " > /dev/null";

	int ret = system(cmd.c_str());
	// grep -c returning a count of 0 returns error code 1, non-zero returns a code of 0
	// ie. the opposite of what you'd expect, so the test should be ==0, rather than !=0
	bool enabled = (ret == 0);

	if (TogglesNoisy)
		printf("Toggles: refresh: %s returned %d (%s)\n", cmd.c_str(), ret, enabled ? "on" : "off");

	toggleDevice->SetBoolProperty(BasicDevice::EPropID::Enabled, enabled);
}

bool Toggles::Worker_HandleMessage(std::shared_ptr<Message> message, WorkerData& workerData)
{
	DeviceMessage& deviceMessage = (DeviceMessage&)*message.get();

	const BasicDevice::EPropID propID = (BasicDevice::EPropID)deviceMessage.mChangedPropID;
	assert(propID == BasicDevice::EPropID::Enabled);

	ToggleDevice* toggleDevice = (ToggleDevice*)deviceMessage.mDevice;
	bool pressed = toggleDevice->GetBoolProperty(propID);

	std::string cmd = pressed ? toggleDevice->mEnable : toggleDevice->mDisable;

	if (TogglesNoisy == false)
		cmd += " > /dev/null";

	int ret = system(cmd.c_str());

	if (TogglesNoisy)
		printf("Toggles: click: %s returned %d\n", cmd.c_str(), ret);

	// note: we'll leave the button state in the 'new' state and assume it worked
	// rather than Refresh()ing now

	return true; // TODO: return value isn't actually used, either remove it or use it for something (eg. requeue message)
}
