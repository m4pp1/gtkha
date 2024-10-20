#pragma once
#include "Device/Derived/Sources/Source.h"
#include "Device/Derived/Sources/BasicDeviceUI.h"
#include "Util/Curl.h"

class OpenMeteoDeviceUI : public DeviceUI
{
public:
	OpenMeteoDeviceUI(Device* device, UIFactory* uiFactory);

	virtual void CopyDeviceStateToUIControls() const override;
	virtual void UIControlStateChangedUpdateDevice(UIControl* control, DeviceMessage& message) override;

private:
	UILabel* mLabel;
};

struct OpenMeteoDevice : Device
{
	OpenMeteoDevice(DeviceFactory* owner) : Device(owner) {}

	struct Weather
	{
		bool  mValid = false;
		float mTemp;
		float mRainChance;
		int   mWMOCode;
		std::string mWeatherName;
	};
	Weather mCurrent;

	virtual THash GetType() const override { return 'DOME'; }
	virtual void Reflect(Reflectable::Data& data) const override
	{
		Device::Reflect(data);
	}

	virtual void RefreshFrom(const Device& srcDevice)
	{
		Device::RefreshFrom(srcDevice);

		const OpenMeteoDevice& srcOpenMeteoDevice = (const OpenMeteoDevice&)srcDevice;
		mCurrent = srcOpenMeteoDevice.mCurrent;
	}
};

class OpenMeteoSource : public Source
{
public:
	OpenMeteoSource(const SecretsReader& secretsConfig);

	virtual Device* CreateDevice() override { return new OpenMeteoDevice(this); }
	virtual DeviceUI* CreateDeviceUI(Device* device, UIFactory* uiFactory) override { return new OpenMeteoDeviceUI(device, uiFactory); }
	virtual void Worker_Populate(DeviceMessageWorkerData& workerData, std::vector<Device*>& devices) override;

protected:
	virtual bool Worker_HandleDeviceMessage(DeviceMessage& deviceMessage, DeviceMessageWorkerData& deviceWorkerData, float& outRequeueDelay) override;

private:
	float mLat, mLong;
};
