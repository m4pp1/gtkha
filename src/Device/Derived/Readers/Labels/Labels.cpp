#include "Device/Derived/Readers/Labels/Labels.h"
#include "Device/DeviceMessage.h"
#include "Util/ParseText.h"
#include "Util/Exec.h"

const bool LabelsNoisy = false;

//
//
//

LabelDeviceUI::LabelDeviceUI(Device* device, UIFactory* uiFactory)
	: DeviceUI(device, uiFactory)
{
	LabelDevice* labelDevice = (LabelDevice*)mDevice;

	int width = labelDevice->mWidth.Get();

	AddControl(mLabel = uiFactory->CreateLabel());
	mLabel->mSizeX.Set(width);

	#ifdef USE_BINDING
	PropertyBinding::Bind(
		labelDevice, &labelDevice->mText, 
		mLabel,      &mLabel->mLabel, 
		USE_BINDING_BIDIRECTIONAL);
	#endif
}

void LabelDeviceUI::CopyDeviceStateToUIControls() const
{
	#ifdef USE_BINDING
	#else
	// read properties
	const char* text = Property(Labels::Prop_Label).GetString();

	// update ui
	UILabel& uiLabel = uiState.Label(Labels::Ctrl_Label);
	uiLabel.mLabel.SetString(text);
	#endif
}

void LabelDeviceUI::UIControlStateChangedUpdateDevice(UIControl* control, DeviceMessage& message)
{
    assert(false);
}

//
//
//

Labels::Labels()
	: Reader("label")
{
}

bool Labels::Read(const HNode& deviceNode, Device* device)
{
	#ifdef READER_SERIALIZE_PROPERTIES
	// TODO: add a defaults mechanism
	//DEFAULTS_IN_DEFS:if (device->Property(Prop_Width ).GetInt() == 0)
	//DEFAULTS_IN_DEFS:	device->Property(Prop_Width ).SetInt(UIControl::Auto);
	return true;
	#else
	const char* label = deviceNode.GetValue("text");
	const char* get = deviceNode.GetValue("getCmd");
	const char* width = deviceNode.GetValue("width");

	if (label && get)
	{
		device->mPropertyData[Prop_Text].SetString(ParseText(label).c_str());
		device->mPropertyData[Prop_GetCmd].SetString(get);
		device->mPropertyData[Prop_Width].SetInt(width ? atoi(width) : UIControl::Auto);

		return true;
	}
	else assert(false);

	return false;
	#endif
}

void Labels::Worker_UpdateState(Device* device)
{
	LabelDevice* labelDevice = (LabelDevice*)device;
	const char* get = labelDevice->mGetCmd.Get();

	Exec::TStringArray lines;
	int ret = Exec::Run(get, false, &lines);
	if (ret == 0)
		if (lines.size())
			labelDevice->mText.Set(ParseText(lines[0]).c_str());
}

bool Labels::Worker_HandleDeviceMessage(DeviceMessage& deviceMessage, DeviceMessageWorkerData& deviceWorkerData, float& outRequeueDelay)
{
	assert(false);

	return true;
}
