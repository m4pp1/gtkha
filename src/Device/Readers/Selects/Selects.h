#pragma once
#include "common.h"
#include "Device/Readers/Reader.h"
#include "Device/DeviceUI.h"

//#define SELECT_HAS_LABEL

class SelectDeviceUI : public DeviceUI
{
public:
	SelectDeviceUI(Device* device) : DeviceUI(device) {}
	virtual void CreateUIControls(UIFactory* factory, UIState& uiState) override;
	virtual void GetUIState(UIState& uiState) const override;
	virtual void UIStateChanged(UIControl* control, UIState& uiState, DeviceMessage& message) override;

private:
	#ifdef SELECT_HAS_LABEL
	UILabel* mLabel;
	#endif
	UISelect* mSelect;
};

struct SelectDevice : public Device
{
	SelectDevice(DeviceFactory* owner) : Device(owner) {}

	IntPropertyData         mSelected = IntPropertyData(-1); // TODO: presumably things like this don't need to be properties any more (unless we're able to bind them to the UIControl property)
	FixedStringPropertyData mEnumCmd;
	FixedStringPropertyData mSetCmd;

	// TODO: obviously this type is not represented as PropertyData so can't be bound
	// let's at least use the same type as the UIControl though
	std::vector<UISelect::Pair> mOptions;

    virtual THash GetType() const override { return 'RSEL'; }
    virtual void Reflect(PropReflectData& data) const override
    {
		Device::Reflect(data);
        data.Add(PropertyDef("selected",   PropertyType::Int ,        offsetof(SelectDevice, mSelected), sizeof(mSelected), PropertyDef::Flag_Ignore));
        data.Add(PropertyDef("enumCmd",    PropertyType::FixedString, offsetof(SelectDevice, mEnumCmd),  sizeof(mEnumCmd),  PropertyDef::Flag_Mandatory));
        data.Add(PropertyDef("setCmd",     PropertyType::FixedString, offsetof(SelectDevice, mSetCmd),   sizeof(mSetCmd),   PropertyDef::Flag_Mandatory));
    }

	virtual void RefreshFrom(const Device& srcDevice) override
	{
		Device::RefreshFrom(srcDevice);

		SelectDevice& selectDevice = (SelectDevice&)srcDevice;
		mOptions = selectDevice.mOptions;
	}
};

class Selects : public Reader
{
public:
	Selects();

	virtual Device* CreateDevice() override { return new SelectDevice(this); }
	virtual DeviceUI* CreateDeviceUI(Device* device) override { return new SelectDeviceUI(device); }
	
protected:
	virtual bool Read(const HNode& deviceNode, Device* device) override;
	virtual void Worker_UpdateState(Device* device) override;

private:
	virtual bool Worker_HandleDeviceMessage(DeviceMessage& deviceMessage, DeviceMessageWorkerData& deviceWorkerData, float& outRequeueDelay) override;
};
