#include "Device/Readers/Buttons/Buttons.h"
#include "Device/DeviceMessage.h"
#include "Device/Page.h"
#include "Device/UIState.h"

const bool ButtonsNoisy = false;

//
//
//

void ButtonDevice::CreateUIControls(UIState& uiState)
{
	uiState.mControls.resize((int)EControlID::Num);
	uiState.mControls[(int)EControlID::Button] = new UIButton;
}

void ButtonDevice::GetUIState(UIState& uiState) const
{
	// read properties

	// update ui
	UIButton& uiButton = uiState.Button((int)EControlID::Button);
	uiButton.mVisible = true;
	uiButton.mEnabled = mValid;
    uiButton.mLabel = mPrettyName;
}

void ButtonDevice::UIStateChanged(int propID, UIState& uiState, DeviceMessage& message)
{
	assert((EPropID)propID == EPropID::Enabled);

	// read ui

	// update other ui elements

	// update device property
}

//
//
//

Buttons::Buttons()
	: Reader("button")
{
    mDefs.resize((int)ButtonDevice::EPropID::Num);
    mDefs[(int)ButtonDevice::EPropID::Enabled] = DevicePropertyDef("enabled", DevicePropertyDef::EType::Bool);
    mDefs[(int)ButtonDevice::EPropID::Click  ] = DevicePropertyDef("click",   DevicePropertyDef::EType::String);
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
		buttonDevice->mPropertyData[(int)ButtonDevice::EPropID::Click].SetString(click);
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

	const ButtonDevice::EPropID propID = (ButtonDevice::EPropID)deviceMessage.mChangedPropID;
	assert(propID == ButtonDevice::EPropID::Enabled);

	ButtonDevice* buttonDevice = (ButtonDevice*)deviceMessage.mDevice;

	std::string cmd = buttonDevice->mPropertyData[(int)ButtonDevice::EPropID::Click].GetString();

	if (ButtonsNoisy == false)
		cmd += " > /dev/null";

	int ret = system(cmd.c_str());

	if (ButtonsNoisy)
		printf("Buttons: click: %s returned %d\n", cmd.c_str(), ret);

	return true;
}
