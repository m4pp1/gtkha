#pragma once
#include "Device/Derived/Sources/Source.h"
#include "Device/Derived/Sources/BasicDeviceUI.h"
#include "Util/Curl.h"

namespace OpenMeteoIcons
{
	void Init();
	void Free();
};

class OpenMeteoSimpleDeviceUI : public DeviceUI
{
public:
	OpenMeteoSimpleDeviceUI(Device* device, UIFactory* uiFactory);

	virtual void CopyDeviceStateToUIControls() const override;
	virtual void UIControlStateChangedUpdateDevice(UIControl* control, DeviceMessage& message) override { assert(false); }

private:
	UILabel* mLabel;
};

class OpenMeteoLargeDeviceUI : public DeviceUI
{
public:
	OpenMeteoLargeDeviceUI(Device* device, UIFactory* uiFactory);

	virtual void CopyDeviceStateToUIControls() const override;
	virtual void UIControlStateChangedUpdateDevice(UIControl* control, DeviceMessage& message) override { assert(false); }

private:
	static const size_t MaxBand = 8; // TODO: ideally this wouldn't just a magic number for the number i can fit on the display

	UIBoxContainer* mHorizontal;
	struct Band
	{
		UILabel* mTime;
		UIImage* mImage;
		UILabel* mState;

		UIBoxContainer* mVertical;

		UIFrame* mFrame;
	};
	mutable Band mBand[MaxBand];
};

struct OpenMeteoDevice : Device
{
	OpenMeteoDevice(DeviceFactory* owner) : Device(owner) {}

	struct Weather
	{
		std::string mTime;
		bool  mIsDay;
		float mTemp;
		float mRainChance;
		int   mWMOCode;
		std::string mWeatherName;
	};
	std::vector<Weather> mWeather;

	virtual THash GetType() const override { return 'DOME'; }
	virtual void Reflect(Reflectable::Data& data) const override
	{
		Device::Reflect(data);
	}

	virtual void RefreshFrom(const Device& srcDevice)
	{
		Device::RefreshFrom(srcDevice);

		const OpenMeteoDevice& srcOpenMeteoDevice = (const OpenMeteoDevice&)srcDevice;
		mWeather = srcOpenMeteoDevice.mWeather;
	}
};

class OpenMeteoSource : public Source
{
public:
	OpenMeteoSource(const SecretsReader& secretsConfig);

	virtual Device* CreateDevice() override { return new OpenMeteoDevice(this); }
	virtual DeviceUI* CreateDeviceUI(Device* device, UIFactory* uiFactory) override { return new OpenMeteoLargeDeviceUI(device, uiFactory); } // TODO: get a string in here?
	virtual void Worker_Populate(DeviceMessageWorkerData& workerData, std::vector<Device*>& devices) override;

protected:
	virtual bool Worker_HandleDeviceMessage(DeviceMessage& deviceMessage, DeviceMessageWorkerData& deviceWorkerData, float& outRequeueDelay) override;

private:
	float mLat, mLong;
};
