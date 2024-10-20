#include "Modules/OpenMeteo/Sources/OpenMeteo.h"
#include "Modules/OpenMeteo/Weather.h"
#include "Device/DeviceMessage.h"
#include "Device/DeviceMessageWorkerData.h"
#include "Util/JsonBuf.h"
#include "Util/Curl.h"

//
//
//

OpenMeteoDeviceUI::OpenMeteoDeviceUI(Device* device, UIFactory* uiFactory)
	: DeviceUI(device, uiFactory)
{
	OpenMeteoDevice* openMeteoDevice = (OpenMeteoDevice*)mDevice;

	mLabel = uiFactory->CreateLabel();
	mLabel->mSizeX.Set(80);
}

void OpenMeteoDeviceUI::CopyDeviceStateToUIControls() const
{
	OpenMeteoDevice* device = (OpenMeteoDevice*)mDevice;

	const OpenMeteoDevice::Weather& current = device->mCurrent;
	if (current.mValid)
	{
		char text[256];
		sprintf(text, "Temp: %.01fc\nRain: %d%%\n%s", current.mTemp, (int)current.mRainChance, current.mWeatherName.c_str());
		mLabel->mLabel.Set(text);
	}
	else
	{
		mLabel->mLabel.Set("no data");
	}
}

void OpenMeteoDeviceUI::UIControlStateChangedUpdateDevice(UIControl* control, DeviceMessage& message)
{
	assert(false);
}

//
//
//

OpenMeteoSource::OpenMeteoSource(const SecretsReader& secretsConfig)
	: Source("openMeteo", secretsConfig)
{
	const char* secretsSection = "Weather"; // generally mName, but we can probably generalise

	if (const char* value = secretsConfig.GetValue(secretsSection, "latitude"))
		mLat = atof(value);

	if (const char* value = secretsConfig.GetValue(secretsSection, "longitude"))
		mLong = atof(value);
}

// TODO: really this should probably be a Reader, but currently Modules can only produce Sources
void OpenMeteoSource::Worker_Populate(DeviceMessageWorkerData& workerData, std::vector<Device*>& devices)
{
	assert(mLong && mLat);

	OpenMeteoDevice* device = (OpenMeteoDevice*)CreateDevice();
	device->mIniID = "weather";
	device->mSourceID = "weather";
	device->mName.Set("weather");
	devices.push_back(device);

	std::vector<WeatherState> datas;
	GetWeatherData(mLat, mLong, datas);
	if (datas.size())
	{
		OpenMeteoDevice::Weather& currentOut = device->mCurrent;
		const WeatherState& currentIn = datas[0];
		
		currentOut.mValid = true;
		currentOut.mTemp       = atof(currentIn.mValue[(int)EWeatherStat::TempActual]);
		currentOut.mRainChance = atof(currentIn.mValue[(int)EWeatherStat::RainChance]);
		currentOut.mWMOCode    = atof(currentIn.mValue[(int)EWeatherStat::WMOCode]);
		currentOut.mWeatherName= GetWeatherDescription(currentOut.mWMOCode, true);
	}
}

bool OpenMeteoSource::Worker_HandleDeviceMessage(DeviceMessage& deviceMessage, DeviceMessageWorkerData& deviceWorkerData, float& outRequeueDelay)
{
	assert(false);

	return true;
}
