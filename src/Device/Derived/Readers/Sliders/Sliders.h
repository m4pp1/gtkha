#pragma once
#include "common.h"
#include "Device/Derived/Readers/Reader.h"

class SliderDeviceUI : public DeviceUI
{
public:
	SliderDeviceUI(Device* device, UIFactory* uiFactory);

	virtual void CopyDeviceStateToUIControls() const override;
	virtual void UIControlStateChangedUpdateDevice(UIControl* control, DeviceMessage& message) override;

private:
	UILabel*  mLabel;
	UISlider* mSlider;
};

struct SliderDevice : Device
{
	SliderDevice(DeviceFactory* owner) : Device(owner) {}

	FloatPropertyData       mValue = FloatPropertyData(0.0f);
	FixedStringPropertyData mGetCmd;
	FixedStringPropertyData mSetCmd;

	virtual THash GetType() const override { return 'RSLI'; }
	virtual void Reflect(Reflectable::Data& data) const override
	{
		Device::Reflect(data);
		_Add(data, "enabled", &mValue,  PropertyDef::Flag_ConfigIgnore   ); // BUG: presumably should have been "value"
		_Add(data, "getCmd",  &mGetCmd, PropertyDef::Flag_ConfigMandatory);
		_Add(data, "setCmd",  &mSetCmd, PropertyDef::Flag_ConfigMandatory);
	}
};

class Sliders : public Reader
{
public:
	Sliders();

	virtual Device* CreateDevice() override { return new SliderDevice(this); }
	virtual DeviceUI* CreateDeviceUI(Device* device, UIFactory* uiFactory) override { return new SliderDeviceUI(device, uiFactory); }
	
protected:
	virtual bool Read(const HNode& deviceNode, Device* device) override;
	virtual void Worker_UpdateState(Device* device) override;

private:
	virtual bool Worker_HandleDeviceMessage(DeviceMessage& deviceMessage, DeviceMessageWorkerData& deviceWorkerData, float& outRequeueDelay) override;
};
