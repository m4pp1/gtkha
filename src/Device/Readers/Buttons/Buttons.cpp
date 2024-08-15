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
    UIButton* button = factory->CreateButton();

	uiState.mControls.resize(Buttons::Ctrl_Num);
	uiState.mControls[Buttons::Ctrl_Button] = button;

    #ifdef USE_BINDING
    BindDeviceProperty(DeviceFactory::Prop_Name, &button->mLabel,   false);
	#endif
	// potentially we could handle this generically, eg. in Readers base, if we add a virtual UIControl* GetMainControl() = 0;
	CopyAssignedDeviceProperty(DeviceFactory::Prop_SizeX, &button->mSizeX);
	CopyAssignedDeviceProperty(DeviceFactory::Prop_SizeY, &button->mSizeY);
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
	mDefs[Prop_LabelSuffix] = PropertyDef("labelSuffix", "",    PropertyDef::Flag_Ignore);
	mDefs[Prop_Enabled    ] = PropertyDef("enabled",     false, PropertyDef::Flag_Ignore);
	mDefs[Prop_ClickCmd   ] = PropertyDef("clickCmd",    "",    PropertyDef::Flag_Mandatory);
}

bool Buttons::Read(const LayoutReader& loader, Device* device)
{
	#ifdef READER_SERIALIZE_PROPERTIES	
	//DEFAULTS_IN_DEFS:device->mPropertyData[Prop_LabelSuffix].SetString("");
	return true;
	#else
	const char* label = loader.GetValue("label");
	const char* click = loader.GetValue("clickCmd");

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

bool Buttons::Worker_HandleMessage(std::shared_ptr<Message> message, MessageWorkerData* workerData, float& outRequeueDelay)
{
	DeviceMessage& deviceMessage = (DeviceMessage&)*message.get();

	assert(deviceMessage.mChangedPropID == Prop_Enabled);

	Device* buttonDevice = deviceMessage.mDevice;

	std::string cmd = buttonDevice->mPropertyData[Prop_ClickCmd].GetString();

	int ret = Exec::Run(cmd.c_str(), !ButtonsNoisy);

	if (ButtonsNoisy)
		printf("Buttons: click: %s returned %d\n", cmd.c_str(), ret);

	return true;
}
