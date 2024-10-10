#pragma once
#include "common.h"
#include "Device/Readers/Reader.h"
#include "Device/DeviceFactory.h"
#include "Device/DeviceUI.h"

class SeparatorDeviceUI : public DeviceUI
{
public:
	SeparatorDeviceUI(Device* device, UIFactory* uiFactory);

	virtual void CopyDeviceStateToUIControls() const override {}
	virtual void UIControlStateChangedUpdateDevice(UIControl* control, DeviceMessage& message) override { assert(false); }

private:
	UISeparator* mSeparator;
};

struct SeparatorDevice : public Device
{
	SeparatorDevice(DeviceFactory* owner) : Device(owner) {}

	IntPropertyData mOrientation;

	virtual THash GetType() const override { return 'RSEP'; }
	virtual void Reflect(Reflectable::Data& data) const override
	{
		Device::Reflect(data);
		data.Find("label")->mFlags &= ~PropertyDef::Flag_ConfigMandatory;

		_Add(data, "orient", &mOrientation, PropertyDef::Flag_ConfigIgnore); // TODO: ignore until we can read enums
	}
};

class Separators : public Reader
{
public:
	Separators();

	virtual Device* CreateDevice() override { return new SeparatorDevice(this); }
	virtual DeviceUI* CreateDeviceUI(Device* device, UIFactory* uiFactory) override { return new SeparatorDeviceUI(device, uiFactory); }

protected:
	virtual bool Read(const HNode& deviceNode, Device* device) override;
	virtual void Worker_UpdateState(Device* device) override {}

private:
	virtual bool Worker_HandleDeviceMessage(DeviceMessage& deviceMessage, DeviceMessageWorkerData& deviceWorkerData, float& outRequeueDelay) override { return true; }
};
