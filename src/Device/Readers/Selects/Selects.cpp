#include "Device/Readers/Selects/Selects.h"
#include "Device/DeviceMessage.h"
#include "Device/Page.h"
#include "Device/UIState.h"
#include <stdlib.h>

//
//
//

const bool SelectsNoisy = true;

//
//
//

void SelectDeviceUI::CreateUIControls(UIState& uiState)
{
	uiState.mControls.resize(Selects::Ctrl_Num);
	uiState.mControls[Selects::Ctrl_Select] = new UISelect;
}

void SelectDeviceUI::GetUIState(UIState& uiState) const
{
	// read properties
	int selected = Property(Selects::Prop_Selected).GetInt();
	int num = Property(Selects::Prop_NumOptions).GetInt();

	// update ui
	UISelect& uiSelect = uiState.Select(Selects::Ctrl_Select);
	uiSelect.mVisible = true;
	uiSelect.mEnabled = mDevice->mValid;

    uiSelect.mOptions.clear();
    for(int i = 0; i < num; ++i)
    {
        const char* option = Property(Selects::Prop_Option0 + i).GetString();
        uiSelect.mOptions.push_back(option);
    }
    uiSelect.mSelected = selected;
}

void SelectDeviceUI::UIStateChanged(int propID, UIState& uiState, DeviceMessage& message)
{
	assert(propID == Selects::Prop_Selected);

	// read ui
	int selected = uiState.Select(propID).mSelected;

	// update other ui elements

	// update device property
	Property(propID).SetInt(selected);
}

//
//
//

Selects::Selects()
	: Reader("select")
{
    mDefs.resize(Prop_Num);
    mDefs[Prop_Selected]   = DevicePropertyDef("selected",   DevicePropertyDef::EType::Int);
    mDefs[Prop_EnumCmd]    = DevicePropertyDef("enumCmd",    DevicePropertyDef::EType::String);
    mDefs[Prop_SetCmd]     = DevicePropertyDef("setCmd",     DevicePropertyDef::EType::String);
    mDefs[Prop_NumOptions] = DevicePropertyDef("numOptions", DevicePropertyDef::EType::Int);

    for(int i = 0; i < Max_Options; ++i)
    {
        char optName[256];
        sprintf(optName, "option%d", i);
        mDefs[i + Prop_Option0] = DevicePropertyDef(optName, DevicePropertyDef::EType::String);
    }
}

bool Selects::Read(const ConfigFile::Section& section, Device* device)
{
	const char* label =   section.GetValue("label");
	const char* enumCmd = section.GetValue("enum");
	const char* setCmd =  section.GetValue("set");
	const char* page =    section.GetValue("page");

	if (label && enumCmd && setCmd)
	{
		device->mIniID = label;
		device->Property(Prop_Selected).SetInt(-1);
		device->Property(Prop_NumOptions).SetInt(0);
		device->Property(Prop_EnumCmd).SetString(enumCmd);
		device->Property(Prop_SetCmd).SetString(setCmd);
		device->mPage = Page::Static_Find(page);
		
		return true;
	}

	return false;

}

void Selects::Worker_UpdateState(Device* device)
{
	std::string cmd = device->mPropertyData[Prop_EnumCmd].GetString();

	if (SelectsNoisy == false)
		cmd += " > /dev/null";

    int selected = -1;
    bool ok = false;
    if (FILE* pipe = popen(cmd.c_str(), "r"))
    {
        int prop = Prop_Option0;
        char buf[256];
        while(fgets(buf, sizeof(buf), pipe) && prop < Prop_Num)
        {
            if (strlen(buf))
            {
                buf[strlen(buf)-1] = 0; // remove \n
        		device->Property(prop++).SetString(buf);
            }
        }
        pclose(pipe);

        int num = prop - Prop_Option0;
   		device->Property(Prop_NumOptions).SetInt(num);

        if (num)
            selected = 0; // TODO: figure out how to set this

        ok = true;
    }
    else
    {
        printf("popen(%s) failed with %s\n", cmd.c_str(), strerror(errno));
    }

	if (SelectsNoisy)
		printf("Selects: refresh: %s (selection %d) returned %d\n", cmd.c_str(), selected, ok);

	device->Property(Prop_Selected).SetInt(selected);
}

bool Selects::Worker_HandleMessage(std::shared_ptr<Message> message, WorkerData& workerData)
{
	DeviceMessage& deviceMessage = (DeviceMessage&)*message.get();

	int propID = deviceMessage.mChangedPropID;
	assert(propID == Prop_Selected);

	Device* toggleDevice = deviceMessage.mDevice;
	int selected = toggleDevice->Property(Prop_Selected).GetInt();
	int numOptions = toggleDevice->Property(Prop_NumOptions).GetInt();

    if (selected >= 0 && selected < numOptions)
    {
        std::string cmd = toggleDevice->mPropertyData[Prop_SetCmd].GetString();
        cmd += " ";

        std::string param = toggleDevice->mPropertyData[Prop_Option0 + selected].GetString();
        cmd += param; // TODO: do we need to quote this?

        if (SelectsNoisy == false)
            cmd += " > /dev/null";

        int ret = system(cmd.c_str());

        if (SelectsNoisy)
            printf("Selects: click: %s returned %d\n", cmd.c_str(), ret);

        // note: we'll leave the control state in the 'new' state and assume it worked
        // rather than Refresh()ing now
    }
    // TODO: else something?

	return true;
}
