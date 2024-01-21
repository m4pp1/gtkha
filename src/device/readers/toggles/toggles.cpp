#include "device/readers/toggles/toggles.h"
#include "device/page.h"
#include <stdlib.h>

//
//
//

const bool TogglesNoisy = false;

//
//
//

void Toggle::RefreshFrom(const Device& srcDevice)
{
	Device::RefreshFrom(srcDevice);

	// since we clone this during Refresh, we need to copy mCheck so Worker_Execute() can use it
	const Toggle& srcToggle = (const Toggle&)srcDevice;
	mCheck = srcToggle.mCheck;
}

void Toggle::GetUIState(UIState& uiState) const
{
	Device::GetUIState(uiState);

	uiState.mEnableButtonEnabled = true; // because we're manual tick, something has to enable us
	uiState.mEnableButtonPressed = mEnabled;
	uiState.mValueSliderEnabled = false;
	uiState.mValueSliderVisible = false;
	uiState.mValue = 0;
}

void Toggle::EnabledClicked(UIState& uiState, DeviceMessage& message)
{
	mEnabled = uiState.mEnableButtonPressed; // should this be default behaviour?

	// payload will be queued in 'message', then run in Worker_Execute()
}

void Toggle::ValueChanged(UIState& uiState, DeviceMessage& message)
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
		Toggle* toggle = (Toggle*)device;

		toggle->mIniID = label;
		toggle->mCheck = check;
		toggle->mEnable = enable;
		toggle->mDisable = disable;
		toggle->mPage = Page::Static_Find(page);
		
		return true;
	}

	return false;

}

void Toggles::Worker_UpdateState(Device* device)
{
	Toggle* toggleDevice = (Toggle*)device;
	std::string cmd = toggleDevice->mCheck;

	if (TogglesNoisy == false)
		cmd += " > /dev/null";

	int ret = system(cmd.c_str());
	// grep -c returning a count of 0 returns error code 1, non-zero returns a code of 0
	// ie. the opposite of what you'd expect, so the test should be ==0, rather than !=0
	bool enabled = (ret == 0);

	if (TogglesNoisy)
		printf("Toggles: refresh: %s returned %d (%s)\n", cmd.c_str(), ret, enabled ? "on" : "off");

	toggleDevice->mEnabled = enabled;
}

bool Toggles::Worker_HandleMessage(std::shared_ptr<Message> message, WorkerData& workerData)
{
	DeviceMessage* deviceMessage = (DeviceMessage*)message.get();
	assert(deviceMessage->mEventType == DeviceMessage::Event::EnableClicked);
	bool pressed = deviceMessage->mEventParam.b;
	Toggle* toggle = (Toggle*)deviceMessage->mDevice;

	std::string cmd = pressed ? toggle->mEnable : toggle->mDisable;

	if (TogglesNoisy == false)
		cmd += " > /dev/null";

	int ret = system(cmd.c_str());

	if (TogglesNoisy)
		printf("Toggles: click: %s returned %d\n", cmd.c_str(), ret);

	// note: we'll leave the button state in the 'new' state and assume it worked
	// rather than Refresh()ing now

	return true; // TODO: return value isn't actually used, either remove it or use it for something (eg. requeue message)
}
