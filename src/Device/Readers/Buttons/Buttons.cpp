#include "Device/Readers/Buttons/Buttons.h"
#include "Device/DeviceMessage.h"
#include "Device/Page.h"

const bool ButtonsNoisy = false;

//
//
//

void ButtonDevice::GetUIState(UIState& uiState) const
{
	BasicDevice::GetUIState(uiState);

	// read properties

	// update ui
    UIButton& uiButton = GetUIEnabledButton(uiState);
    UISlider& uiSlider = GetUIValueSlider(uiState);

	uiButton.mPressed = false;
	
	uiSlider.mEnabled = false;
	uiSlider.mVisible = false;
	uiSlider.mValue = 0;
}

void ButtonDevice::UIStateChanged(int propID, UIState& uiState, DeviceMessage& message)
{
	switch((EPropID)propID)
	{
	case EPropID::Enabled:
		{
			// read ui

			// update other ui elements
			uiState.GetButton(propID).mPressed = false; // pop button out

			// update device property
		}
		break;

	case EPropID::Value:
		assert(false);
		break;
	}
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

	const BasicDevice::EPropID propID = (BasicDevice::EPropID)deviceMessage.mChangedPropID;
	assert(propID == BasicDevice::EPropID::Enabled);

	ButtonDevice* buttonDevice = (ButtonDevice*)deviceMessage.mDevice;

	std::string cmd = buttonDevice->mClick;

	if (ButtonsNoisy == false)
		cmd += " > /dev/null";

	int ret = system(cmd.c_str());

	if (ButtonsNoisy)
		printf("Buttons: click: %s returned %d\n", cmd.c_str(), ret);

	return true;
}
