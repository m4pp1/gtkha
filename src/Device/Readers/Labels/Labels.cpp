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
    label->mSizeX = width;
	uiState.mControls[Labels::Ctrl_Label] = label;
	#ifdef USE_BINDING
	BindDeviceProperty(Labels::Prop_Label, &label->mLabel, USE_BINDING_BIDIRECTIONAL);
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
	mDefs.resize(Prop_Num);
	mDefs[Prop_Label ] = PropertyDef("label",  PropertyDef::EType::String);
	mDefs[Prop_Width ] = PropertyDef("width",  PropertyDef::EType::Int);
	mDefs[Prop_GetCmd] = PropertyDef("getCmd", PropertyDef::EType::String);
}

bool Labels::Read(const ConfigFile::Section& section, Device* device)
{
	const char* label = section.GetValue("label");
	const char* get = section.GetValue("get");
    const char* width = section.GetValue("width");

	if (label && get)
	{
		device->mPropertyData[Prop_Label].SetString(ParseText(label).c_str());
		device->mPropertyData[Prop_GetCmd].SetString(get);
        device->mPropertyData[Prop_Width].SetInt(width ? atoi(width) : UIControl::Auto);

		return true;
	}
    else assert(false);

	return false;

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

            device->Property(Prop_Label).SetString(ParseText(buf).c_str());
        }
		pclose(pipe);
    }
}

bool Labels::Worker_HandleMessage(std::shared_ptr<Message> message, WorkerData& workerData)
{
    assert(false);

	return true;
}
