#include "buttons.h"
#include "device/page.h"

const bool ButtonsNoisy = false;

//
//
//

void ButtonDevice::GetUIState(UIState& uiState) const
{
	Device::GetUIState(uiState);

    UIButton& uiButton = uiState.GetButton(Device::EPropID::Enabled);
    UISlider& uiSlider = uiState.GetSlider(Device::EPropID::Value);

	uiButton.mPressed = false;
	
	uiSlider.mEnabled = false;
	uiSlider.mVisible = false;
	uiSlider.mValue = 0;
}

void ButtonDevice::EnabledClicked(UIState& uiState, DeviceMessage& message)
{
    UIButton& uiButton = uiState.GetButton(Device::EPropID::Enabled);

	// pop button out
	uiButton.mPressed = false;
}

void ButtonDevice::ValueChanged(UIState& uiState, DeviceMessage& message)
{
	assert(false);
}

//
//
//

Buttons::Buttons()
	: Reader("button")
{
}

bool Buttons::Read(const ConfigFile::Section& section, Device* device)
{
	const char* label = section.GetValue("label");
	const char* click = section.GetValue("click");
	const char* page = section.GetValue("page");

	if (label && click && page)
	{
		ButtonDevice* buttonDevice = (ButtonDevice*)device;

		buttonDevice->mIniID = label;
		buttonDevice->mClick = click;
		buttonDevice->mPage = Page::Static_Find(page);

		return true;
	}

	return false;

}

void Buttons::Worker_UpdateState(Device* device)
{
	// no state to update
}

bool Buttons::Worker_HandleMessage(std::shared_ptr<Message> message, WorkerData& workerData)
{
	DeviceMessage& deviceMessage = (DeviceMessage&)*message.get();
	assert(deviceMessage.mEventType == DeviceMessage::Event::EnableClicked);
	bool pressed = deviceMessage.mEventParam.b;
	ButtonDevice* buttonDevice = (ButtonDevice*)deviceMessage.mDevice;

	std::string cmd = buttonDevice->mClick;

	if (ButtonsNoisy == false)
		cmd += " > /dev/null";

	int ret = system(cmd.c_str());

	if (ButtonsNoisy)
		printf("Buttons: click: %s returned %d\n", cmd.c_str(), ret);

	return true;
}
