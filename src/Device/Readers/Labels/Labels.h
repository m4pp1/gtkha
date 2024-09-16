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

struct LabelDevice : Device
{
	LabelDevice(DeviceFactory* owner) : Device(owner) {}

	FixedStringPropertyData mText; // normally using 'label' would suffice, but we change it, which isn't supported
	IntPropertyData         mWidth  = IntPropertyData(UIControl::Auto);
	FixedStringPropertyData mGetCmd;

	virtual THash GetType() const override { return 'RLAB'; }
	virtual void Reflect(Reflectable::Data& data) const override
	{
		Device::Reflect(data);
		data.Find("label")->mFlags &= ~PropertyDef::Flag_ConfigMandatory;

		_Add(data, "text",   &mText,   PropertyDef::Flag_ConfigParseText);
		_Add(data, "width",  &mWidth,  0);
		_Add(data, "getCmd", &mGetCmd, PropertyDef::Flag_ConfigMandatory);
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
