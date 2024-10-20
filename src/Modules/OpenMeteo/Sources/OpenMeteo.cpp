#include "Modules/OpenMeteo/Sources/OpenMeteo.h"
#include "Modules/OpenMeteo/Weather.h"
#include "Device/DeviceMessage.h"
#include "Device/DeviceMessageWorkerData.h"
#include "Util/JsonBuf.h"
#include "Util/Curl.h"

//
//
//

OpenMeteoSimpleDeviceUI::OpenMeteoSimpleDeviceUI(Device* device, UIFactory* uiFactory)
	: DeviceUI(device, uiFactory)
{
	OpenMeteoDevice* openMeteoDevice = (OpenMeteoDevice*)mDevice;

	mLabel = uiFactory->CreateLabel();
	mLabel->mSizeX.Set(80);
}

void OpenMeteoSimpleDeviceUI::CopyDeviceStateToUIControls() const
{
	OpenMeteoDevice* device = (OpenMeteoDevice*)mDevice;

	if (device->mWeather.size())
	{
		const OpenMeteoDevice::Weather& current = device->mWeather[0];

		char text[256];
		sprintf(text, "Temp: %.01fc\nRain: %d%%\n%s", current.mTemp, (int)current.mRainChance, current.mWeatherName.c_str());
		mLabel->mLabel.Set(text);
	}
	else
	{
		mLabel->mLabel.Set("no data");
	}
}

//
//
//

OpenMeteoLargeDeviceUI::OpenMeteoLargeDeviceUI(Device* device, UIFactory* uiFactory)
	: DeviceUI(device, uiFactory)
{
	OpenMeteoDevice* openMeteoDevice = (OpenMeteoDevice*)mDevice;

	UIBoxContainer::Setup* setup = new UIBoxContainer::Setup(EOrientation::Horizontal);
	for(int i = 0; i < MaxBand; ++i)
	{
		Band& band = mBand[i];

		band.mLabel = uiFactory->CreateLabel();
		band.mLabel->mSizeX.Set(80);

		setup->AddChild(band.mLabel, false, false, 5);
	}

	mHorizontal = uiFactory->CreateBoxContainer(setup);
}

void OpenMeteoLargeDeviceUI::CopyDeviceStateToUIControls() const
{
	OpenMeteoDevice* device = (OpenMeteoDevice*)mDevice;

	for(int i = 0; i < MaxBand; ++i)
	{
		// TODO: we're writing to locals from a const method, this is only possible because i've marked the member mutable.
		// really we should be updating the data somewhere else and merely copying it to the controls here.
		Band& band = mBand[i];

		if (i < device->mWeather.size())
		{
			const OpenMeteoDevice::Weather& weather = device->mWeather[i];

			char text[256];
			sprintf(text, "Time: %s\nTemp: %.01fc\nRain: %d%%\n%s", 
				weather.mTime.c_str(),
				weather.mTemp,
				(int)weather.mRainChance, 
				weather.mWeatherName.c_str());
			band.mLabel->mLabel.Set(text);
		}
		else
		{
			band.mLabel->mLabel.Set("no data");
		}
	}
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
		for(const WeatherState& weatherIn : datas)
		{
			OpenMeteoDevice::Weather weatherOut;

			const char* time = weatherIn.mValue[(int)EWeatherStat::Time];
			if (const char* t = strchr(time, 'T'))
				weatherOut.mTime = t + 1;

			weatherOut.mTemp       = atof(weatherIn.mValue[(int)EWeatherStat::TempActual]);
			weatherOut.mRainChance = atof(weatherIn.mValue[(int)EWeatherStat::RainChance]);
			weatherOut.mWMOCode    = atof(weatherIn.mValue[(int)EWeatherStat::WMOCode]);
			weatherOut.mWeatherName= GetWeatherDescription(weatherOut.mWMOCode, true);

			device->mWeather.push_back(weatherOut);
		}
	}
}

bool OpenMeteoSource::Worker_HandleDeviceMessage(DeviceMessage& deviceMessage, DeviceMessageWorkerData& deviceWorkerData, float& outRequeueDelay)
{
	assert(false);

	return true;
}
