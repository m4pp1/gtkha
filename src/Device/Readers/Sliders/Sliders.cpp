#include "Device/Readers/Sliders/Sliders.h"
#include "Device/DeviceMessage.h"
#include "Util/Exec.h"
#include <stdlib.h>

//
//
//

const bool SlidersNoisy = false;
#define SLIDERS_USE_BANGS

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
	mDefs[Prop_Value]  = PropertyDef("value",  0.0f);
	mDefs[Prop_GetCmd] = PropertyDef("getCmd", "",   PropertyDef::Flag_Mandatory);
	mDefs[Prop_SetCmd] = PropertyDef("setCmd", "",   PropertyDef::Flag_Mandatory);
}

bool Sliders::Read(const HNode& deviceNode, Device* device)
{
	#ifdef READER_SERIALIZE_PROPERTIES
	// possibly Flag_Mandatory_NonEmpty is good, i'd rather assert than enforce it though
	std::string getCmd = device->mPropertyData[Prop_GetCmd].GetString();
	std::string setCmd = device->mPropertyData[Prop_SetCmd].GetString();
	std::string label =  device->mPropertyData[Prop_Name].GetString();

	assertm(getCmd.length(), "%s: slider has empty getCmd - likely indicates parse error\n", label.c_str());
	assertm(setCmd.length(), "%s: slider has empty getCmd - likely indicates parse error\n", label.c_str());
	return true;
	#else
	const char* label = deviceNode.GetValue("label");
	const char* getCmd = deviceNode.GetValue("getCmd");
	const char* setCmd = deviceNode.GetValue("setCmd");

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

	#ifdef SLIDERS_USE_BANGS
	Exec::TStringArray results;
	int errorlevel = Exec::Run(cmd.c_str(), false, &results);
	if (errorlevel == 0)
	{
		for(const std::string& stlLine : results)
		{
			const char* line = stlLine.c_str();

			float value = 0;
			if (sscanf(line, "%f", &value) == 1)
			{
				if (SlidersNoisy)
					printf("Sliders: refresh: %s returned %.02f\n", cmd.c_str(), value);

				device->Property(Prop_Value).SetFloat(value);
			}

			return;
		}
	}
	#else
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
	#endif
}

bool Sliders::Worker_HandleDeviceMessage(DeviceMessage& deviceMessage, DeviceMessageWorkerData& deviceWorkerData, float& outRequeueDelay)
{
	int propID = deviceMessage.mChangedPropID;
	assert(propID == Prop_Value);

	Device* toggleDevice = deviceMessage.mDevice;
	float value = toggleDevice->Property(propID).GetFloat();

	char cmd[512];
	sprintf(cmd, "%s %.02f", toggleDevice->mPropertyData[Prop_SetCmd].GetString(), value);

	#ifdef SLIDERS_USE_BANGS
	int ret = Exec::Run(cmd, !SlidersNoisy, nullptr);
	#else
	if (SlidersNoisy == false)
		strcat(cmd, " > /dev/null");

	int ret = system(cmd);
	#endif

	if (SlidersNoisy)
		printf("Sliders: click: %s returned %d\n", cmd, ret);

	return true;
}
