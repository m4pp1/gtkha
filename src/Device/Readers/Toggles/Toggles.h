#pragma once
#include "common.h"
#include "Device/Readers/Reader.h"
#include "Device/DeviceUI.h"

class ToggleDeviceUI : public DeviceUI
{
public:
	ToggleDeviceUI(Device* device, UIFactory* uiFactory);

	virtual void CopyDeviceStateToUIControls() const override;
	virtual void UIControlStateChangedUpdateDevice(UIControl* control, DeviceMessage& message) override;

private:
	UIToggleButton* mButton;
};

struct ToggleDevice : Device
{
	ToggleDevice(DeviceFactory* owner) : Device(owner) {}

	BoolPropertyData        mEnabled = BoolPropertyData(false);
	FixedStringPropertyData mCheckCmd;
	FixedStringPropertyData mEnableCmd;
	FixedStringPropertyData mDisableCmd;

	virtual THash GetType() const override { return 'RTOG'; }
	virtual void Reflect(Reflectable::Data& data) const override
	{
		Device::Reflect(data);
		_Add(data, "enabled",    &mEnabled,    PropertyDef::Flag_ConfigIgnore);
		_Add(data, "checkCmd",   &mCheckCmd,   PropertyDef::Flag_ConfigMandatory);
		_Add(data, "enableCmd",  &mEnableCmd,  PropertyDef::Flag_ConfigMandatory);
		_Add(data, "disableCmd", &mDisableCmd, PropertyDef::Flag_ConfigMandatory);
	}
};

class Toggles : public Reader
{
public:
	Toggles();

	virtual Device* CreateDevice() override { return new ToggleDevice(this); }
	virtual DeviceUI* CreateDeviceUI(Device* device, UIFactory* uiFactory) override { return new ToggleDeviceUI(device, uiFactory); }
	
protected:
	virtual bool Read(const HNode& deviceNode, Device* device) override;
	virtual void Worker_UpdateState(Device* device) override;

private:
	virtual bool Worker_HandleDeviceMessage(DeviceMessage& deviceMessage, DeviceMessageWorkerData& deviceWorkerData, float& outRequeueDelay) override;
};
