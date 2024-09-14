#pragma once
#include "common.h"
#include "Device/Readers/Reader.h"
#include "Device/DeviceUI.h"

class ToggleDeviceUI : public DeviceUI
{
public:
	ToggleDeviceUI(Device* device) : DeviceUI(device) {}
	virtual void CreateUIControls(UIFactory* factory, UIState& uiState) override;
	virtual void GetUIState(UIState& uiState) const override;
	virtual void UIStateChanged(UIControl* control, UIState& uiState, DeviceMessage& message) override;

private:
	UIToggleButton* mButton;
};

struct ToggleDevice : Device
{
	ToggleDevice(DeviceFactory* owner) : Device(owner) {}

	BoolPropertyData mEnabled = BoolPropertyData(false);
	FixedStringPropertyData mCheckCmd;
	FixedStringPropertyData mEnableCmd;
	FixedStringPropertyData mDisableCmd;

    virtual THash GetType() const override { return 'RTOG'; }
    virtual void Reflect(PropReflectData& data) const override
    {
		Device::Reflect(data);
        _Add(data, "enabled",    &mEnabled,    PropertyDef::Flag_Ignore); // i hadn't originally marked this as ignore, but i think it is
        _Add(data, "checkCmd",   &mCheckCmd,   PropertyDef::Flag_Mandatory);
        _Add(data, "enableCmd",  &mEnableCmd,  PropertyDef::Flag_Mandatory);
        _Add(data, "disableCmd", &mDisableCmd, PropertyDef::Flag_Mandatory);
    }
};

class Toggles : public Reader
{
public:
	Toggles();

	virtual Device* CreateDevice() override { return new ToggleDevice(this); }
	virtual DeviceUI* CreateDeviceUI(Device* device) override { return new ToggleDeviceUI(device); }
	
protected:
	virtual bool Read(const HNode& deviceNode, Device* device) override;
	virtual void Worker_UpdateState(Device* device) override;

private:
	virtual bool Worker_HandleDeviceMessage(DeviceMessage& deviceMessage, DeviceMessageWorkerData& deviceWorkerData, float& outRequeueDelay) override;
};
