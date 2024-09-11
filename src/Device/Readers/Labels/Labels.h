#pragma once
#include "common.h"
#include "Device/Readers/Reader.h"
#include "Device/DeviceFactory.h"
#include "Device/DeviceUI.h"

class LabelDeviceUI : public DeviceUI
{
public:
	LabelDeviceUI(Device* device) : DeviceUI(device) {}
	virtual void CreateUIControls(UIFactory* factory, UIState& uiState) override;
	virtual void GetUIState(UIState& uiState) const override;
	virtual void UIStateChanged(UIControl* control, UIState& uiState, DeviceMessage& message) override;

private:
	UILabel* mLabel;
};

struct LabelDevice : public Device
{
	LabelDevice(DeviceFactory* owner) : Device(owner) {}

	FixedStringPropertyData mText; // normally using 'label' would suffice, but we change it, which isn't supported
	IntPropertyData         mWidth  = IntPropertyData(UIControl::Auto);
	FixedStringPropertyData mGetCmd;

    virtual THash GetType() const override { return 'RLAB'; }
    virtual void Reflect(PropReflectData& data) const override
    {
		// eek, how: mDefs[Prop_Name].ClrFlagMask(PropertyDef::Flag_Mandatory);
        data.Add(PropertyDef("text",   PropertyType::FixedString, offsetof(LabelDevice, mText),   sizeof(mText),   PropertyDef::Flag_ParseText));
        data.Add(PropertyDef("width",  PropertyType::Int,         offsetof(LabelDevice, mWidth),  sizeof(mWidth),  0));
        data.Add(PropertyDef("getCmd", PropertyType::FixedString, offsetof(LabelDevice, mGetCmd), sizeof(mGetCmd), PropertyDef::Flag_Mandatory));
    }
};

class Labels : public Reader
{
public:
	Labels();
	virtual Device* CreateDevice() override { return new LabelDevice(this); }
	virtual DeviceUI* CreateDeviceUI(Device* device) override { return new LabelDeviceUI(device); }

protected:
	virtual bool Read(const HNode& deviceNode, Device* device) override;
	virtual void Worker_UpdateState(Device* device) override;
	virtual bool NeedsSyncUpdate() override { return true; }

private:
	virtual bool Worker_HandleDeviceMessage(DeviceMessage& deviceMessage, DeviceMessageWorkerData& deviceWorkerData, float& outRequeueDelay) override;
};
