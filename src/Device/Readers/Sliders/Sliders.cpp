#include "Device/Readers/Sliders/Sliders.h"
#include "Device/DeviceMessage.h"
#include "Device/Page.h"
#include "Device/UIState.h"
#include <stdlib.h>

//
//
//

const bool SlidersNoisy = false;

//
//
//

void SliderDeviceUI::CreateUIControls(UIState& uiState)
{
	uiState.mControls.resize(Sliders::Ctrl_Num);
	uiState.mControls[Sliders::Ctrl_Label] = new UILabel;
	uiState.mControls[Sliders::Ctrl_Slider] = new UISlider;
}

void SliderDeviceUI::GetUIState(UIState& uiState) const
{
	// read properties
    float value = Property(Sliders::Prop_Value).GetFloat();

	// update ui
    UILabel& uiLabel = uiState.Label(Sliders::Ctrl_Label);
    uiLabel.mLabel = mDevice->mIniID;

	UISlider& uiSlider = uiState.Slider(Sliders::Ctrl_Slider);
	uiSlider.mValue = value;

	uiLabel.mVisible = uiSlider.mVisible = true;
	uiLabel.mEnabled = uiSlider.mEnabled = mDevice->mValid;
}

void SliderDeviceUI::UIStateChanged(int propID, UIState& uiState, DeviceMessage& message)
{
	assert(propID == Sliders::Prop_Value);

	// read ui
    float value = uiState.Slider(propID).mValue;

	// update other ui elements

	// update device property
	Property(propID).SetFloat(value);
}

//
//
//

Sliders::Sliders()
	: Reader("slider")
{
    mDefs.resize(Prop_Num);
    mDefs[Prop_Dummy]  = DevicePropertyDef("dummy",  DevicePropertyDef::EType::Float);
    mDefs[Prop_Value]  = DevicePropertyDef("value",  DevicePropertyDef::EType::Float);
    mDefs[Prop_GetCmd] = DevicePropertyDef("getCmd", DevicePropertyDef::EType::String);
    mDefs[Prop_SetCmd] = DevicePropertyDef("setCmd", DevicePropertyDef::EType::String);
}

bool Sliders::Read(const ConfigFile::Section& section, Device* device)
{
	const char* label = section.GetValue("label");
	const char* getCmd = section.GetValue("getcmd");
	const char* setCmd = section.GetValue("setcmd");
	const char* page = section.GetValue("page");

	if (label && getCmd && setCmd)
	{
		device->mIniID = label;
		device->Property(Prop_GetCmd).SetString(getCmd);
		device->Property(Prop_SetCmd).SetString(setCmd);
		device->mPage = Page::Static_Find(page);
		
		return true;
	}

	return false;
}

void Sliders::Worker_UpdateState(Device* device)
{
	std::string cmd = device->mPropertyData[Prop_GetCmd].GetString();

    #if 0 // we need the output (but maybe it doesn't need to go to the console)
	if (SlidersNoisy == false)
		cmd += " > /dev/null";
    #endif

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
