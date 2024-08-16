#include "Device/Readers/Labels/Labels.h"
#include "Device/DeviceMessage.h"
#include "Util/ParseText.h"

const bool LabelsNoisy = false;

//
//
//

void LabelDeviceUI::CreateUIControls(UIFactory* factory, UIState& uiState)
{
	int width = Property(Labels::Prop_Width).GetInt();

	uiState.mControls.resize(Labels::Ctrl_Num);

    UILabel* label = factory->CreateLabel();
    label->mSizeX.SetInt(width);
	uiState.mControls[Labels::Ctrl_Label] = label;
	#ifdef USE_BINDING
	BindDeviceProperty(Labels::Prop_Text, &label->mLabel, USE_BINDING_BIDIRECTIONAL);
	#endif
}

void LabelDeviceUI::GetUIState(UIState& uiState) const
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

void LabelDeviceUI::UIStateChanged(int controlID, UIState& uiState, DeviceMessage& message)
{
    assert(false);
}

//
//
//

Labels::Labels()
	: Reader("label")
{
	mDefs[Prop_Name].ClrFlagMask(PropertyDef::Flag_Mandatory); // see Prop_Text declaration

	mDefs.resize(Prop_Num);
	mDefs[Prop_Text  ] = PropertyDef("text",   "",              PropertyDef::Flag_ParseText);
	mDefs[Prop_Width ] = PropertyDef("width",  UIControl::Auto);
	mDefs[Prop_GetCmd] = PropertyDef("getCmd", "",              PropertyDef::Flag_Mandatory);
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
	const char* get = device->Property(Prop_GetCmd).GetString();

	if (FILE* pipe = popen(get, "r"))
	{
		char buf[256];
		if (fgets(buf, sizeof(buf), pipe) && strlen(buf) > 1)
        {
            buf[strlen(buf)-1] = 0; // remove \n

            device->Property(Prop_Text).SetString(ParseText(buf).c_str());
        }
		pclose(pipe);
    }
}

bool Labels::Worker_HandleDeviceMessage(DeviceMessage& deviceMessage, DeviceMessageWorkerData& deviceWorkerData, float& outRequeueDelay)
{
    assert(false);

	return true;
}
