#pragma once
#include "Device/Derived/Sources/Source.h"
#include "Device/Derived/Sources/BasicDeviceUI.h"
#include "Util/Curl.h"
#include "Modules/Calendar/Calendar.h"

class CalendarDeviceUI : public DeviceUI
{
public:
	CalendarDeviceUI(Device* device, UIFactory* uiFactory);

	virtual void CopyDeviceStateToUIControls() const override;
	virtual void UIControlStateChangedUpdateDevice(UIControl* control, DeviceMessage& message) override { assert(false); }

private:
	static const size_t MaxDays = 7;
	static const size_t MaxRows = 3; // otherwise we'll keep extending and push the gutter off the bottom >_<

	UIBoxContainer* mHorizontal;
	struct Record
	{
		UILabel* mTime;
		UILabel* mRows[MaxRows];
		UISeparator* mSeparator; // in the absence of a grid, this looks ok

		UIBoxContainer* mVertical;

		UIFrame* mFrame;
	};
	mutable Record mRecords[MaxDays];
};

struct CalendarDevice : Device
{
	CalendarDevice(DeviceFactory* owner) : Device(owner) {}

	std::vector<Day> mDays;

	virtual THash GetType() const override { return 'DCAL'; }
	virtual void Reflect(Reflectable::Data& data) const override
	{
		Device::Reflect(data);
	}

	virtual void RefreshFrom(const Device& srcDevice)
	{
		Device::RefreshFrom(srcDevice);

		const CalendarDevice& srcOpenMeteoDevice = (const CalendarDevice&)srcDevice;
		mDays = srcOpenMeteoDevice.mDays;
	}
};

class CalendarSource : public Source
{
public:
	CalendarSource(const SecretsReader& secretsConfig);

	virtual Device* CreateDevice() override { return new CalendarDevice(this); }
	virtual DeviceUI* CreateDeviceUI(Device* device, UIFactory* uiFactory) override { return new CalendarDeviceUI(device, uiFactory); }
	virtual void Worker_Populate(DeviceMessageWorkerData& workerData, std::vector<Device*>& devices) override;

protected:
	virtual bool Worker_HandleDeviceMessage(DeviceMessage& deviceMessage, DeviceMessageWorkerData& deviceWorkerData, float& outRequeueDelay) override;

private:
	std::string mClientID, mClientSecret, mRefreshToken;
};
