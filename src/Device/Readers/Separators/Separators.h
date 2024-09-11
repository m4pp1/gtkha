#pragma once
#include "common.h"
#include "Device/Readers/Reader.h"
#include "Device/DeviceFactory.h"
#include "Device/DeviceUI.h"

class SeparatorDeviceUI : public DeviceUI
{
public:
	SeparatorDeviceUI(Device* device) : DeviceUI(device) {}
	virtual void CreateUIControls(UIFactory* factory, UIState& uiState) override;
	virtual void GetUIState(UIState& uiState) const override {}
	virtual void UIStateChanged(UIControl* control, UIState& uiState, DeviceMessage& message) override { assert(false); }

private:
	UISeparator* mSeparator;
};

struct SeparatorDevice : public Device
{
	SeparatorDevice(DeviceFactory* owner) : Device(owner) {}

	IntPropertyData mOrientation;

    virtual THash GetType() const override { return 'RSEP'; }
    virtual void Reflect(PropReflectData& data) const override
    {
		// eek, how: mDefs[Prop_Name].ClrFlagMask(PropertyDef::Flag_Mandatory);
        data.Add(PropertyDef("orient", PropertyType::Int, offsetof(SeparatorDevice, mOrientation), sizeof(mOrientation), PropertyDef::Flag_Ignore)); // ignore until we can read enums
    }
};

class Separators : public Reader
{
public:
	Separators();

	virtual Device* CreateDevice() override { return new SeparatorDevice(this); }
	virtual DeviceUI* CreateDeviceUI(Device* device) override { return new SeparatorDeviceUI(device); }

protected:
	virtual bool Read(const HNode& deviceNode, Device* device) override;
	virtual void Worker_UpdateState(Device* device) override {}

private:
	virtual bool Worker_HandleDeviceMessage(DeviceMessage& deviceMessage, DeviceMessageWorkerData& deviceWorkerData, float& outRequeueDelay) override { return true; }
};
