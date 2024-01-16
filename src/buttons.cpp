#include "buttons.h"

const bool ButtonsNoisy = false;

//
//
//

bool Button::Read(const ConfigFile::Section& section)
{
	const char* label = section.GetValue("label");
	const char* click = section.GetValue("click");
	const char* page = section.GetValue("page");

	if (label && click && page)
	{
		mIniID = label;
		mClick = click;
		mPage = page;

		return true;
	}

	return false;
}

void Button::GetUIState(UIState& uiState) const
{
	Device::GetUIState(uiState);

	uiState.mEnableButtonEnabled = true; // because we're manual tick, something has to enable us
	uiState.mEnableButtonPressed = false;
	uiState.mValueSliderEnabled = false;
	uiState.mValueSliderVisible = false;
	uiState.mValue = 0;
}

void Button::EnabledClicked(UIState& uiState, DeviceMessage& message)
{
	// pop button out
	uiState.mEnableButtonPressed = false;
}

void Button::ValueChanged(UIState& uiState, DeviceMessage& message)
{
	assert(false);
}

void Button::Worker_Execute(bool enabled)
{
	std::string cmd = mClick;

	if (ButtonsNoisy == false)
		cmd += " > /dev/null";

	int ret = system(cmd.c_str());

	if (ButtonsNoisy)
		printf("Buttons: click: %s returned %d\n", cmd.c_str(), ret);
}

//
//
//

Button* Buttons::CreateDevice(const ConfigFile::Section& section)
{
	Button* button = new Button;
	if (button->Read(section))
		return button;

	delete button;
	return nullptr;
}

bool Buttons::Worker_HandleMessage(std::shared_ptr<Message> message, WorkerData& workerData)
{
	DeviceMessage* deviceMessage = (DeviceMessage*)message.get();

	assert(deviceMessage->mEventType == DeviceMessage::Event::EnableClicked);
	bool pressed = deviceMessage->mEventParam.b;

	Button* button = (Button*)deviceMessage->mDevice;
	button->Worker_Execute(pressed);

	return true;
}
