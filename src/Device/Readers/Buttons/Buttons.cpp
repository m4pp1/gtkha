#include "Device/Readers/Buttons/Buttons.h"
#include "Device/DeviceMessage.h"
#include "Util/ParseText.h"
#include "Util/Exec.h"

const bool ButtonsNoisy = false;

//
//
//

void ButtonDeviceUI::CreateUIControls(UIFactory* factory, UIState& uiState)
{
	ButtonDevice* buttonDevice = (ButtonDevice*)mDevice;
	UIButton* button = factory->CreateButton();

	mButton = button;
	uiState.mControls.push_back(button);

	#ifdef USE_BINDING // TODO: mLabelSuffix is not being used
	PropertyBinding::Bind(
		buttonDevice, &buttonDevice->mName, 
		mButton,      &mButton->mLabel, 
		false);
	#endif
	// potentially we could handle this generically, eg. in Readers base, if we add a virtual UIControl* GetMainControl() = 0;
	if (buttonDevice->mSizeX.Get() != UIControl::Auto) mButton->mSizeX = buttonDevice->mSizeX.Get();
	if (buttonDevice->mSizeY.Get() != UIControl::Auto) mButton->mSizeY = buttonDevice->mSizeY.Get();
}

void ButtonDeviceUI::GetUIState(UIState& uiState) const
{
	#ifdef USE_BINDING
	#else
	// read properties

	// update ui
	UIButton& uiButton = uiState.Button(Buttons::Ctrl_Button);
	uiButton.mLabel.SetString(mDevice->Property(DeviceFactory::Prop_Name).GetString());
	#endif
}

void ButtonDeviceUI::UIStateChanged(UIControl* control, UIState& uiState, DeviceMessage& message)
{
	assert(control == mButton);

	// read ui

	// update other ui elements

	// update device property

	// setup message
	ButtonDevice* buttonDevice = (ButtonDevice*)mDevice;
	message.mChangedProperty = &buttonDevice->mEnabled;
}

//
//
//

Buttons::Buttons()
	: Reader("button")
{
}

bool Buttons::Read(const HNode& deviceNode, Device* device)
{
	#ifdef READER_SERIALIZE_PROPERTIES	
	//DEFAULTS_IN_DEFS:device->mPropertyData[Prop_LabelSuffix].SetString("");
	return true;
	#else
	const char* label = deviceNode.GetValue("label");
	const char* click = deviceNode.GetValue("clickCmd");

	if (label && click)
	{
		device->mPropertyData[Prop_Name].SetString(ParseText(label)); // ensure we ParseText()
		device->mPropertyData[Prop_LabelSuffix].SetString("");
		device->mPropertyData[Prop_ClickCmd].SetString(click);

		return true;
	}
    else assert(false);

	return false;
	#endif
}

void Buttons::Worker_UpdateState(Device* device)
{
	// no state to update
}

bool Buttons::Worker_HandleDeviceMessage(DeviceMessage& deviceMessage, DeviceMessageWorkerData& deviceWorkerData, float& outRequeueDelay)
{
	ButtonDevice* buttonDevice = (ButtonDevice*)deviceMessage.mDevice;
	assert(deviceMessage.mChangedProperty == &buttonDevice->mEnabled);

	std::string cmd = buttonDevice->mClickCmd.Get();
	int ret = Exec::Run(cmd.c_str(), !ButtonsNoisy);

	if (ButtonsNoisy)
		printf("Buttons: click: %s returned %d\n", cmd.c_str(), ret);

	return true;
}
