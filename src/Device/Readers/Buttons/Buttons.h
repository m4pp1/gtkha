#pragma once
#include "common.h"
#include "Device/Readers/Reader.h"
#include "Device/DeviceFactory.h"
#include "Device/DeviceUI.h"

class ButtonDeviceUI : public DeviceUI
{
public:
	ButtonDeviceUI(Device* device) : DeviceUI(device) {}
	virtual void CreateUIControls(UIFactory* factory, UIState& uiState) override;
	virtual void GetUIState(UIState& uiState) const override;
	virtual void UIStateChanged(UIControl* control, UIState& uiState, DeviceMessage& message) override;

private:
	UIButton* mButton;
};

struct ButtonDevice : Device
{
	ButtonDevice(DeviceFactory* owner) : Device(owner) {}

	FixedStringPropertyData mLabelSuffix;
	BoolPropertyData        mEnabled     = BoolPropertyData(false);
	FixedStringPropertyData mClickCmd;

    virtual THash GetType() const override { return 'RBUT'; }
    virtual void Reflect(PropReflectData& data) const override
    {
		Device::Reflect(data); // TODO: how did image, label, separator work without this
        data.Add(PropertyDef("labelSuffix", PropertyType::FixedString, offsetof(ButtonDevice, mLabelSuffix), sizeof(mLabelSuffix), PropertyDef::Flag_Ignore));
        data.Add(PropertyDef("enabled",     PropertyType::Bool,        offsetof(ButtonDevice, mEnabled),     sizeof(mEnabled),     PropertyDef::Flag_Ignore));
        data.Add(PropertyDef("clickCmd",    PropertyType::FixedString, offsetof(ButtonDevice, mClickCmd),    sizeof(mClickCmd),    PropertyDef::Flag_Mandatory));
    }
};

class Buttons : public Reader
{
public:
	Buttons();

	virtual Device* CreateDevice() override { return new ButtonDevice(this); }
	virtual DeviceUI* CreateDeviceUI(Device* device) override { return new ButtonDeviceUI(device); }

protected:
	virtual bool Read(const HNode& deviceNode, Device* device) override;
	virtual void Worker_UpdateState(Device* device) override;

private:
	virtual bool Worker_HandleDeviceMessage(DeviceMessage& deviceMessage, DeviceMessageWorkerData& deviceWorkerData, float& outRequeueDelay) override;
};
