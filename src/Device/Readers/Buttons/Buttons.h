#pragma once
#include "common.h"
#include "Device/Readers/Reader.h"
#include "Device/DeviceUI.h"

class ButtonDeviceUI : public DeviceUI
{
public:
	ButtonDeviceUI(Device* device, UIFactory* uiFactory);

	virtual void CopyDeviceStateToUIControls() const override;
	virtual void UIControlStateChangedUpdateDevice(UIControl* control, DeviceMessage& message) override;

private:
	UIButton* mButton;
};

struct ButtonDevice : Device
{
	ButtonDevice(DeviceFactory* owner) : Device(owner) {}

	FixedStringPropertyData mClickCmd;

	virtual THash GetType() const override { return 'RBUT'; }
	virtual void Reflect(Reflectable::Data& data) const override
	{
		Device::Reflect(data);
		_Add(data, "clickCmd",    &mClickCmd,    PropertyDef::Flag_ConfigMandatory);
	}
};

class Buttons : public Reader
{
public:
	Buttons();

	virtual Device* CreateDevice() override { return new ButtonDevice(this); }
	virtual DeviceUI* CreateDeviceUI(Device* device, UIFactory* uiFactory) override { return new ButtonDeviceUI(device, uiFactory); }

protected:
	virtual bool Read(const HNode& deviceNode, Device* device) override;
	virtual void Worker_UpdateState(Device* device) override;

private:
	virtual bool Worker_HandleDeviceMessage(DeviceMessage& deviceMessage, DeviceMessageWorkerData& deviceWorkerData, float& outRequeueDelay) override;
};
