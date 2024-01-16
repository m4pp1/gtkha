#include "toggles.h"
#include <stdlib.h>

//
//
//

const bool TogglesNoisy = false;

//
//
//

bool Toggle::Read(const ConfigFile::Section& section)
{
	const char* label = section.GetValue("label");
	const char* check = section.GetValue("check");
	const char* enable = section.GetValue("enable");
	const char* disable = section.GetValue("disable");
	const char* page = section.GetValue("page");

	if (label && check && enable && disable)
	{
		mIniID = label;
		mCheck = check;
		mEnable = enable;
		mDisable = disable;
		mPage = page ? page : ""; // TODO: resolve to Page (and validate) now?
		return true;
	}

	return false;
}

void Toggle::GetUIState(UIState& uiState) const
{
	Device::GetUIState(uiState);

	// slow: run the command synchronously
	std::string cmd = mCheck;

	if (TogglesNoisy == false)
		cmd += " > /dev/null";

	int ret = system(cmd.c_str());
	// grep -c returning a count of 0 returns error code 1, non-zero returns a code of 0
	// ie. the opposite of what you'd expect, so the test should be ==0, rather than !=0
	bool enabled = (ret == 0);

	if (TogglesNoisy)
		printf("Toggles: refresh: %s returned %d (%s)\n", cmd.c_str(), ret, enabled ? "on" : "off");

	// not great :(
	Toggle* nonConstThis = const_cast<Toggle*>(this);
	nonConstThis->mEnabled = enabled;

	//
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

void Toggle::Worker_Execute(bool enabled)
{
	std::string cmd = enabled ? mEnable : mDisable;

	if (TogglesNoisy == false)
		cmd += " > /dev/null";

	int ret = system(cmd.c_str());

	if (TogglesNoisy)
		printf("Toggles: click: %s returned %d\n", cmd.c_str(), ret);

	// note: we'll leave the button state in the 'new' state and assume it worked
	// rather than Refresh()ing now
}

//
//
//

Toggle* Toggles::CreateDevice(const ConfigFile::Section& section) // bit odd, but aimed to be the same as Source
{
	Toggle* toggle = new Toggle;
	if (toggle->Read(section))
		return toggle;

	delete toggle;
	return nullptr;
}

bool Toggles::Worker_HandleMessage(std::shared_ptr<Message> message, WorkerData& workerData)
{
	DeviceMessage* deviceMessage = (DeviceMessage*)message.get();

	assert(deviceMessage->mEventType == DeviceMessage::Event::EnableClicked);
	bool pressed = deviceMessage->mEventParam.b;

	Toggle* toggle = (Toggle*)deviceMessage->mDevice;
	toggle->Worker_Execute(pressed);

	return true; // TODO: return value isn't actually used, either remove it or use it for something (eg. requeue message)
}
