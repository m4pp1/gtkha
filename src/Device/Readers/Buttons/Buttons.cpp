#include "Device/Readers/Buttons/Buttons.h"
#include "Device/DeviceMessage.h"
#include "Device/Page.h"
#include "Util/ParseText.h"

const bool ButtonsNoisy = false;

//
//
//

void ButtonDeviceUI::CreateUIControls(UIFactory* factory, UIState& uiState)
{
	uiState.mControls.resize(Buttons::Ctrl_Num);
	uiState.mControls[Buttons::Ctrl_Button] = factory->CreateButton();
}

void ButtonDeviceUI::GetUIState(UIState& uiState) const
{
	// read properties

	// update ui
	UIButton& uiButton = uiState.Button(Buttons::Ctrl_Button);
	uiButton.mVisible = true;
	uiButton.mEnabled = mDevice->mValid;
	uiButton.mLabel = mDevice->mPrettyName;
}

void ButtonDeviceUI::UIStateChanged(int controlID, UIState& uiState, DeviceMessage& message)
{
	assert(controlID == Buttons::Ctrl_Button);

	// read ui

	// update other ui elements

	// update device property

	// setup message
	message.mChangedPropID = Buttons::Prop_Enabled;
}

//
//
//

Buttons::Buttons()
	: Reader("button")
{
	mDefs.resize(Prop_Num);
	mDefs[Prop_Enabled ] = DevicePropertyDef("enabled",  DevicePropertyDef::EType::Bool);
	mDefs[Prop_ClickCmd] = DevicePropertyDef("clickCmd", DevicePropertyDef::EType::String);
}

bool Buttons::Read(const ConfigFile::Section& section, Device* device)
{
	const char* label = section.GetValue("label");
	const char* click = section.GetValue("click");
	const char* page = section.GetValue("page");

	if (label && click && page)
	{
		device->mIniID = ParseText(label); // TODO: #IsItALabel
		device->mPropertyData[Prop_ClickCmd].SetString(click);
		device->mPage = Page::Static_Find(page);

		return true;
	}
    else assert(false);

	return false;

}

void Buttons::Worker_UpdateState(Device* device)
{
	// no state to update
}

bool Buttons::Worker_HandleMessage(std::shared_ptr<Message> message, WorkerData& workerData)
{
	DeviceMessage& deviceMessage = (DeviceMessage&)*message.get();

	assert(deviceMessage.mChangedPropID == Prop_Enabled);

	Device* buttonDevice = deviceMessage.mDevice;

	std::string cmd = buttonDevice->mPropertyData[Prop_ClickCmd].GetString();

	if (ButtonsNoisy == false)
		cmd += " > /dev/null";

	int ret = system(cmd.c_str());

	if (ButtonsNoisy)
		printf("Buttons: click: %s returned %d\n", cmd.c_str(), ret);

	return true;
}
