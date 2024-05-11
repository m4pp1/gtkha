#include "Device/Readers/Sliders/Sliders.h"
#include "Device/DeviceMessage.h"
#include <stdlib.h>

//
//
//

const bool SlidersNoisy = false;

//
//
//

void SliderDeviceUI::CreateUIControls(UIFactory* factory, UIState& uiState)
{
	UILabel*  label  = factory->CreateLabel();
	UISlider* slider = factory->CreateSlider();

	uiState.mControls.resize(Sliders::Ctrl_Num);
	uiState.mControls[Sliders::Ctrl_Label]  = label;
	uiState.mControls[Sliders::Ctrl_Slider] = slider;

    #ifdef USE_BINDING
    BindDeviceProperty(DeviceFactory::Prop_Name,  &label->mLabel,  false);
    BindDeviceProperty(Sliders::Prop_Value,       &slider->mValue, USE_BINDING_BIDIRECTIONAL);
	#endif
}

void SliderDeviceUI::GetUIState(UIState& uiState) const
{
    #ifdef USE_BINDING
	#else
	// read properties
	float value = Property(Sliders::Prop_Value).GetFloat();

	// update ui
	UILabel& uiLabel = uiState.Label(Sliders::Ctrl_Label);
	uiLabel.mLabel.SetString(Property(DeviceFactory::Prop_Name).GetString());

	UISlider& uiSlider = uiState.Slider(Sliders::Ctrl_Slider);
	uiSlider.mValue.SetFloat(value);
	#endif
}

void SliderDeviceUI::UIStateChanged(int controlID, UIState& uiState, DeviceMessage& message)
{
	assert(controlID == Sliders::Ctrl_Slider);

    #ifdef USE_BINDING
	message.mChangedPropID = Sliders::Prop_Value;
	#else
	// read ui
	float value = uiState.Slider(controlID).mValue.GetFloat();

	// update other ui elements

	// update device property
	int propID = Sliders::Prop_Value;
	Property(propID).SetFloat(value);

	// setup message
	message.mChangedPropID = propID;
	#endif
}

//
//
//

Sliders::Sliders()
	: Reader("slider")
{
	mDefs.resize(Prop_Num);
	mDefs[Prop_Value]  = PropertyDef("value",  PropertyDef::EType::Float);
	mDefs[Prop_GetCmd] = PropertyDef("getCmd", PropertyDef::EType::String, PropertyDef::Flag_Mandatory);
	mDefs[Prop_SetCmd] = PropertyDef("setCmd", PropertyDef::EType::String, PropertyDef::Flag_Mandatory);
}

bool Sliders::Read(const ConfigFile::Section& section, Device* device)
{
	#ifdef READER_SERIALIZE_PROPERTIES
	return true;
	#else
	const char* label = section.GetValue("label");
	const char* getCmd = section.GetValue("getCmd");
	const char* setCmd = section.GetValue("setCmd");

	if (label && getCmd && setCmd)
	{
		device->Property(Prop_Name  ).SetString(label);
		device->Property(Prop_GetCmd).SetString(getCmd);
		device->Property(Prop_SetCmd).SetString(setCmd);
		
		return true;
	}
    else assert(false);

	return false;
	#endif
}

void Sliders::Worker_UpdateState(Device* device)
{
	std::string cmd = device->mPropertyData[Prop_GetCmd].GetString();

	if (FILE* pipe = popen(cmd.c_str(), "r"))
	{
		float value = 0;
		if (fscanf(pipe, "%f", &value) == 1)
		{
			if (SlidersNoisy)
				printf("Sliders: refresh: %s returned %.02f\n", cmd.c_str(), value);

			device->Property(Prop_Value).SetFloat(value);
		}

		pclose(pipe);
	}
	else
		printf("popen(%s) failed with %s\n", cmd.c_str(), strerror(errno));
}

bool Sliders::Worker_HandleMessage(std::shared_ptr<Message> message, WorkerData& workerData)
{
	DeviceMessage& deviceMessage = (DeviceMessage&)*message.get();

	int propID = deviceMessage.mChangedPropID;
	assert(propID == Prop_Value);

	Device* toggleDevice = deviceMessage.mDevice;
	float value = toggleDevice->Property(propID).GetFloat();

	char cmd[512];
	sprintf(cmd, "%s %.02f", toggleDevice->mPropertyData[Prop_SetCmd].GetString(), value);

	if (SlidersNoisy == false)
		strcat(cmd, " > /dev/null");

	int ret = system(cmd);

	if (SlidersNoisy)
		printf("Sliders: click: %s returned %d\n", cmd, ret);

	return true; // TODO: return value isn't actually used, either remove it or use it for something (eg. requeue message)
}
