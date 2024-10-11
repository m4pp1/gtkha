#include "Device/Derived/Readers/Selects/Selects.h"
#include "Device/DeviceMessage.h"
#include "Util/ParseText.h"
#include "Util/Exec.h"
#include <stdlib.h>

//
//
//

const bool SelectsNoisy = false;

//
//
//

SelectDeviceUI::SelectDeviceUI(Device* device, UIFactory* uiFactory)
	: DeviceUI(device, uiFactory)
{
	SelectDevice* selectDevice = (SelectDevice*)mDevice;

	#ifdef SELECT_HAS_LABEL
	mLabel = factory->CreateLabel();
	uiState.mControls.push_back(mLabel);
	#endif
	
	AddControl(mSelect = uiFactory->CreateSelect());
}

void SelectDeviceUI::CopyDeviceStateToUIControls() const
{
	SelectDevice* selectDevice = (SelectDevice*)mDevice;

	// read properties

	// update ui
	#ifdef SELECT_HAS_LABEL
	UILabel& uiLabel = uiState.Label(Selects::Ctrl_Label);
	uiLabel.mVisible = true;
	uiLabel.mEnabled = mDevice->mValid;
	uiLabel.mLabel = mDevice->mPrettyName;
	#endif

	mSelect->mVisible = true;
	mSelect->mEnabled = selectDevice->mValid;

	mSelect->mOptions = selectDevice->mOptions;
	mSelect->mSelected = selectDevice->mSelected.Get();
}

void SelectDeviceUI::UIControlStateChangedUpdateDevice(UIControl* control, DeviceMessage& message)
{
	SelectDevice* selectDevice = (SelectDevice*)mDevice;
	assert(control == mSelect);

	// read ui
	int selected = mSelect->mSelected;

	// update other ui elements

	// update device property
	selectDevice->mSelected = selected;

	// setup message
	message.mChangedProperty = &selectDevice->mSelected; // TODO: is this weird? here the property is a property of the Device rather than the UIControl
}

//
//
//

Selects::Selects()
	: Reader("select")
{
}

bool Selects::Read(const HNode& deviceNode, Device* device)
{
	#ifdef READER_SERIALIZE_PROPERTIES
	// TODO: support defaults
	//DEFAULTS_IN_DEFS:device->Property(Prop_Selected).SetInt(-1);
	//DEFAULTS_IN_DEFS:device->Property(Prop_NumOptions).SetInt(0);
	return true;
	#else
	const char* label   = deviceNode.GetValue("label");
	const char* enumCmd = deviceNode.GetValue("enumCmd");
	const char* setCmd =  deviceNode.GetValue("setCmd");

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
	SelectDevice* selectDevice = (SelectDevice*)device;
	const char* cmd = selectDevice->mEnumCmd.Get();

	int selected = -1;
	bool ok = true;

	selectDevice->mSelected = -1;
	selectDevice->mOptions.clear();

	Exec::TStringArray lines;
	int ret = Exec::Run(cmd, !SelectsNoisy, &lines);
	if (ret == 0)
	{
		for(std::string& line : lines)
		{
			char* buf = const_cast<char*>(line.c_str()); // mmm tasty corruption

			if (strlen(buf))
			{
				char* last = buf + strlen(buf) -1;
				if (*last == '*')
				{
					*last = 0;
					selected = selectDevice->mOptions.size();
				}

				char* delimit = strchr(buf, ',');
				char* text = buf;
				if (delimit)
				{
					*delimit = 0;
					text = delimit + 1;
				}

				UISelect::Pair pair;
				pair.mID = buf;
				pair.mText = text;
				selectDevice->mOptions.push_back(pair);
			}
		}
	}
	else
		ok = false;

	if (selectDevice->mOptions.size() && selected == -1)
		selected = 0; // concession to user error

	if (SelectsNoisy)
		printf("Selects: refresh: %s (selection %d) returned %d\n", cmd, selected, ok);

	selectDevice->mSelected = selected;
}

bool Selects::Worker_HandleDeviceMessage(DeviceMessage& deviceMessage, DeviceMessageWorkerData& deviceWorkerData, float& outRequeueDelay)
{
	SelectDevice* selectDevice = (SelectDevice*)deviceMessage.mDevice;
	assert(deviceMessage.mChangedProperty == &selectDevice->mSelected);

	Device* toggleDevice = deviceMessage.mDevice;
	int selected = selectDevice->mSelected.Get();
	int numOptions = (int)selectDevice->mOptions.size();

	if (selected >= 0 && selected < numOptions)
	{
		std::string cmd = selectDevice->mSetCmd.Get();
		cmd += " ";

		const std::string& param = selectDevice->mOptions[selected].mID;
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
