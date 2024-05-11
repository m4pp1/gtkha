#include "Device/Readers/Selects/Selects.h"
#include "Device/DeviceMessage.h"
#include "Util/ParseText.h"
#include <stdlib.h>

//
//
//

const bool SelectsNoisy = true;

//
//
//

void SelectDeviceUI::CreateUIControls(UIFactory* factory, UIState& uiState)
{
	uiState.mControls.resize(Selects::Ctrl_Num);
	#ifdef SELECT_HAS_LABEL
	uiState.mControls[Selects::Ctrl_Label] = factory->CreateLabel();
	#endif
	uiState.mControls[Selects::Ctrl_Select] = factory->CreateSelect();
}

void SelectDeviceUI::GetUIState(UIState& uiState) const
{
	// read properties
	int selected = Property(Selects::Prop_Selected).GetInt();
	int num = Property(Selects::Prop_NumOptions).GetInt();

	// update ui
	#ifdef SELECT_HAS_LABEL
	UILabel& uiLabel = uiState.Label(Selects::Ctrl_Label);
	uiLabel.mVisible = true;
	uiLabel.mEnabled = mDevice->mValid;
	uiLabel.mLabel = mDevice->mPrettyName;
	#endif

	UISelect& uiSelect = uiState.Select(Selects::Ctrl_Select);
	uiSelect.mVisible = true;
	uiSelect.mEnabled = mDevice->mValid;

	uiSelect.mOptions.clear();
	for(int i = 0; i < num; ++i)
	{
		UISelect::Pair pair;
		pair.mID = Property(Selects::Prop_ID0 + i).GetString();
		pair.mText = Property(Selects::Prop_Text0 + i).GetString();
		uiSelect.mOptions.push_back(pair);
	}
	uiSelect.mSelected = selected;
}

void SelectDeviceUI::UIStateChanged(int controlID, UIState& uiState, DeviceMessage& message)
{
	assert(controlID == Selects::Ctrl_Select);

	// read ui
	int selected = uiState.Select(controlID).mSelected;

	// update other ui elements

	// update device property
	int propID = Selects::Prop_Selected;
	Property(propID).SetInt(selected);

	// setup message
	message.mChangedPropID = propID;
}

//
//
//

Selects::Selects()
	: Reader("select")
{
	mDefs.resize(Prop_Num);
	mDefs[Prop_Selected]   = PropertyDef("selected",   PropertyDef::EType::Int,    PropertyDef::Flag_Ignore);
	mDefs[Prop_EnumCmd]    = PropertyDef("enumCmd",    PropertyDef::EType::String, PropertyDef::Flag_Mandatory);
	mDefs[Prop_SetCmd]     = PropertyDef("setCmd",     PropertyDef::EType::String, PropertyDef::Flag_Mandatory);
	mDefs[Prop_NumOptions] = PropertyDef("numOptions", PropertyDef::EType::Int,    PropertyDef::Flag_Ignore);

	for(int i = 0; i < Max_Options; ++i)
	{
		char optName[256];

		sprintf(optName, "id%d", i);
		mDefs[i + Prop_ID0] = PropertyDef(optName, PropertyDef::EType::String);

		sprintf(optName, "text%d", i);
		mDefs[i + Prop_Text0] = PropertyDef(optName, PropertyDef::EType::String);
	}
}

bool Selects::Read(const ConfigFile::Section& section, Device* device)
{
	#ifdef READER_SERIALIZE_PROPERTIES
	// TODO: support defaults
	device->Property(Prop_Selected).SetInt(-1);
	device->Property(Prop_NumOptions).SetInt(0);
	return true;
	#else
	const char* label   = section.GetValue("label");
	const char* enumCmd = section.GetValue("enumCmd");
	const char* setCmd =  section.GetValue("setCmd");

	if (label && enumCmd && setCmd)
	{
		device->Property(Prop_Name).SetString(ParseText(label));
		device->Property(Prop_Selected).SetInt(-1);
		device->Property(Prop_NumOptions).SetInt(0);
		device->Property(Prop_EnumCmd).SetString(enumCmd);
		device->Property(Prop_SetCmd).SetString(setCmd);
		
		return true;
	}
    else assert(false);

	return false;
	#endif
}

void Selects::Worker_UpdateState(Device* device)
{
	std::string cmd = device->mPropertyData[Prop_EnumCmd].GetString();

	if (SelectsNoisy == false)
		cmd += " > /dev/null";

	int selected = -1;
	bool ok = true;
	if (FILE* pipe = popen(cmd.c_str(), "r"))
	{
		int num = 0;
		char buf[256];
		while(fgets(buf, sizeof(buf), pipe) && num < Max_Options)
		{
			if (strlen(buf))
			{
				buf[strlen(buf)-1] = 0; // remove \n

				if (strlen(buf))
				{
					char* last = buf + strlen(buf) -1;
					if (*last == '*')
					{
						*last = 0;
						selected = num;
					}

					char* delimit = strchr(buf, ',');
					char* text = buf;
					if (delimit)
					{
						*delimit = 0;
						text = delimit + 1;
					}

					device->Property(Prop_ID0 + num).SetString(buf);
					device->Property(Prop_Text0 + num).SetString(text);
					num++;
				}
			}
		}
		pclose(pipe);

		if (num && selected == -1)
			selected = 0; // concession to user error

		device->Property(Prop_NumOptions).SetInt(num);
	}
	else
	{
		printf("popen(%s) failed with %s\n", cmd.c_str(), strerror(errno));
		ok = false;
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

		std::string param = toggleDevice->mPropertyData[Prop_ID0 + selected].GetString();
		cmd += param; // TODO: do we need to quote this?

		if (SelectsNoisy == false)
			cmd += " > /dev/null";

		int ret = system(cmd.c_str());

		if (SelectsNoisy)
			printf("Selects: click: %s returned %d\n", cmd.c_str(), ret);

		// note: we'll leave the control state in the 'new' state and assume it worked
		// rather than Refresh()ing now
	}
	else
		printf("Selects: invalid selection %d (num=%d)", selected, numOptions);

	return true;
}
