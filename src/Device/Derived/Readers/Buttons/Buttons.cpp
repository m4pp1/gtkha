#include "Device/Derived/Readers/Buttons/Buttons.h"
#include "Device/DeviceMessage.h"
#include "Util/ParseText.h"
#include "Util/Exec.h"

const bool ButtonsNoisy = false;

//
//
//

ButtonDeviceUI::ButtonDeviceUI(Device* device, UIFactory* uiFactory)
	: DeviceUI(device, uiFactory)
{
	ButtonDevice* buttonDevice = (ButtonDevice*)mDevice;
	UIButton* button = uiFactory->CreateButton();

	AddControl(mButton = button);

	#ifdef USE_BINDING
	PropertyBinding::Bind(
		buttonDevice, &buttonDevice->mName, 
		mButton,      &mButton->mLabel, 
		false);
	#endif
	
	// TODO: #copyassigned used to handle this, the quirk is we need to know where to copy it
	if (buttonDevice->mSizeX.Get() != UIControl::Auto) mButton->mSizeX = buttonDevice->mSizeX.Get();
	if (buttonDevice->mSizeY.Get() != UIControl::Auto) mButton->mSizeY = buttonDevice->mSizeY.Get();
}

void ButtonDeviceUI::CopyDeviceStateToUIControls() const
{
	#ifdef USE_BINDING
	#else
	// read properties

	// update ui
	UIButton& uiButton = uiState.Button(Buttons::Ctrl_Button);
	uiButton.mLabel.SetString(mDevice->Property(DeviceFactory::Prop_Name).GetString());
	#endif
}

void ButtonDeviceUI::UIControlStateChangedUpdateDevice(UIControl* control, DeviceMessage& message)
{
	assert(control == mButton);

	// read ui

	// update other ui elements

	// update device property

	// setup message
	ButtonDevice* buttonDevice = (ButtonDevice*)mDevice;
	message.mChangedProperty = &buttonDevice->mClickCmd; // arbitrary choice: we need to set this to something to get a message generated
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
	assert(deviceMessage.mChangedProperty == &buttonDevice->mClickCmd);

	std::string cmd = buttonDevice->mClickCmd.Get();
	int ret = Exec::Run(cmd.c_str(), !ButtonsNoisy);

	if (ButtonsNoisy)
		printf("Buttons: click: %s returned %d\n", cmd.c_str(), ret);

	return true;
}
