#pragma once
#include "common.h"
#include "Device/Readers/Reader.h"
#include "Device/DeviceUI.h"

class SliderDeviceUI : public DeviceUI
{
public:
	SliderDeviceUI(Device* device) : DeviceUI(device) {}
	virtual void CreateUIControls(UIFactory* factory, UIState& uiState) override;
	virtual void GetUIState(UIState& uiState) const override;
	virtual void UIStateChanged(UIControl* control, UIState& uiState, DeviceMessage& message) override;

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
    virtual void Reflect(PropReflectData& data) const override
    {
		Device::Reflect(data);
        data.Add(PropertyDef("enabled", PropertyType::Float,       offsetof(SliderDevice, mValue),  sizeof(mValue),  PropertyDef::Flag_Ignore)); // i hadn't originally marked this as ignore, but i think it is
        data.Add(PropertyDef("getCmd",  PropertyType::FixedString, offsetof(SliderDevice, mGetCmd), sizeof(mGetCmd), PropertyDef::Flag_Mandatory));
        data.Add(PropertyDef("setCmd",  PropertyType::FixedString, offsetof(SliderDevice, mSetCmd), sizeof(mSetCmd), PropertyDef::Flag_Mandatory));
    }
};

class Sliders : public Reader
{
public:
	Sliders();

	virtual Device* CreateDevice() override { return new SliderDevice(this); }
	virtual DeviceUI* CreateDeviceUI(Device* device) override { return new SliderDeviceUI(device); }
	
protected:
	virtual bool Read(const HNode& deviceNode, Device* device) override;
	virtual void Worker_UpdateState(Device* device) override;

private:
	virtual bool Worker_HandleDeviceMessage(DeviceMessage& deviceMessage, DeviceMessageWorkerData& deviceWorkerData, float& outRequeueDelay) override;
};
