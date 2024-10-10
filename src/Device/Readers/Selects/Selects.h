#pragma once
#include "common.h"
#include "Device/Readers/Reader.h"
#include "Device/DeviceUI.h"

//#define SELECT_HAS_LABEL

class SelectDeviceUI : public DeviceUI
{
public:
	SelectDeviceUI(Device* device, UIFactory* uiFactory);

	virtual void CopyDeviceStateToUIControls() const override;
	virtual void UIControlStateChangedUpdateDevice(UIControl* control, DeviceMessage& message) override;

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
	virtual void Reflect(Reflectable::Data& data) const override
	{
		Device::Reflect(data);
		_Add(data, "selected",   &mSelected, PropertyDef::Flag_ConfigIgnore);
		_Add(data, "enumCmd",    &mEnumCmd,  PropertyDef::Flag_ConfigMandatory);
		_Add(data, "setCmd",     &mSetCmd,   PropertyDef::Flag_ConfigMandatory);
	}

	virtual void RefreshFrom(const Device& srcDevice) override
	{
		Device::RefreshFrom(srcDevice);

		const SelectDevice& selectDevice = (const SelectDevice&)srcDevice;
		mOptions = selectDevice.mOptions;
	}
};

class Selects : public Reader
{
public:
	Selects();

	virtual Device* CreateDevice() override { return new SelectDevice(this); }
	virtual DeviceUI* CreateDeviceUI(Device* device, UIFactory* uiFactory) override { return new SelectDeviceUI(device, uiFactory); }
	
protected:
	virtual bool Read(const HNode& deviceNode, Device* device) override;
	virtual void Worker_UpdateState(Device* device) override;

private:
	virtual bool Worker_HandleDeviceMessage(DeviceMessage& deviceMessage, DeviceMessageWorkerData& deviceWorkerData, float& outRequeueDelay) override;
};
