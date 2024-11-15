#include "Modules/OpenMeteo/Sources/OpenMeteo.h"
#include "Modules/OpenMeteo/Weather.h"
#include "Modules/OpenMeteo/WeatherDescriptions.h"
#include "Device/DeviceMessage.h"
#include "Device/DeviceMessageWorkerData.h"
#include "Util/JsonBuf.h"
#include "Util/Curl.h"
#include <gdk-pixbuf/gdk-pixbuf.h> // TODO: #pixbuf obviously not very portable

//
//
//

namespace OpenMeteoIcons
{
	const int IconMax = 100;
	GdkPixbuf* gPixBuf[IconMax][2];

	void Init()
	{
		memset(gPixBuf, 0, sizeof(gPixBuf));

		for(const WeatherData* weather = &gWeather[0]; weather->mWMO != -1; ++weather)
		{
			for(int dn = 0; dn < 2; ++dn)
			{
				int code = weather->mWMO;
				char name[256];
				sprintf(name, "data/weather/%d%c.png", code, dn ? 'd': 'n');

				assert(code < IconMax);
				GError* error = nullptr;
				#if 0 // 100x100
				gPixBuf[code][dn] = gdk_pixbuf_new_from_file(name, &error);
				#elif 0
				int size = 48; // we can almost get away with 64, but we have a lot of buttons beneath us
				gPixBuf[code][dn] = gdk_pixbuf_new_from_file_at_size(name, size, size, &error);
				#else
				const int input_size = 100; // image dimension
				const int valid_size = 66;  // used area at the centre of that image
				const int output_size = 48;

				float scale = (float)valid_size / (float)input_size;
				float offset = (input_size-valid_size)/2;
				offset *= (float)output_size / (float)input_size;
				offset = -offset;

				GdkPixbuf* input = gdk_pixbuf_new_from_file(name, &error);
				GdkPixbuf* output = gdk_pixbuf_new(GDK_COLORSPACE_RGB, true, 8, output_size, output_size);

				int r = 0, g = 173, b = 173, a = 255; // sky-ish colour
				int fill = (r << 24) | (g << 16) | (b << 8) | a;
				gdk_pixbuf_fill(output, fill);
				gdk_pixbuf_composite(
					input, output,
					0, 0, output_size, output_size, 
					offset, offset, scale, scale,
					GDK_INTERP_BILINEAR, 255);

				gPixBuf[code][dn] = output;
				g_object_unref(input);
				#endif
			}
		}
	}

	void Free()
	{
		for(int i = 0; i < IconMax; ++i)
			for(int dn = 0; dn < 2; ++dn)
				if (gPixBuf[i][dn])
					g_object_unref(gPixBuf[i][dn]);
	}
}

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

	UIBoxContainer::Setup* hSetup = new UIBoxContainer::Setup(EOrientation::Horizontal, 0, true);
	for(int i = 0; i < MaxBand; ++i)
	{
		Band& band = mBand[i];

		band.mTime = uiFactory->CreateLabel(UILabel::EEllipsize::None, true);

		band.mImage = uiFactory->CreateImage();

		band.mState = uiFactory->CreateLabel(UILabel::EEllipsize::Start, true);

		UIBoxContainer::Setup* vSetup = new UIBoxContainer::Setup(EOrientation::Vertical);
		vSetup->AddChild(band.mTime,  false, false, 5);
		vSetup->AddChild(band.mImage, false, false, 5);
		vSetup->AddChild(band.mState, false, false, 5);
		band.mVertical = uiFactory->CreateBoxContainer(vSetup);

		UIFrame::Setup* fSetup = new UIFrame::Setup;
		fSetup->AddChild(band.mVertical);
		band.mFrame = uiFactory->CreateFrame(fSetup);

		hSetup->AddChild(band.mFrame, false, false, 5);
	}

	mHorizontal = uiFactory->CreateBoxContainer(hSetup);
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
			sprintf(text, "%s", weather.mTime.c_str());
			band.mTime->mLabel.Set(text);

			#if 0
			sprintf(text, "%s\n%.01fc - %d%%", 
				weather.mWeatherName.c_str(), 
				weather.mTemp, (int)weather.mRainChance);
			#else
			sprintf(text, "%.01fc\n%d%% rain", 
				weather.mTemp, (int)weather.mRainChance);
			#endif
			band.mState->mLabel.Set(text);

			band.mImage->mPixBuf = OpenMeteoIcons::gPixBuf[weather.mWMOCode][weather.mIsDay];
		}
		else
		{
			band.mTime->mLabel.Set("no data");
			band.mImage->mPixBuf = nullptr;
			band.mState->mLabel.Set("");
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
			weatherOut.mIsDay      = weatherIn.mIsDay;
			weatherOut.mRainChance = atof(weatherIn.mValue[(int)EWeatherStat::RainChance]);
			weatherOut.mWMOCode    = atof(weatherIn.mValue[(int)EWeatherStat::WMOCode]);
			weatherOut.mWeatherName= GetWeatherDescription(weatherOut.mWMOCode, weatherIn.mIsDay);

			device->mWeather.push_back(weatherOut);
		}
	}
}

bool OpenMeteoSource::Worker_HandleDeviceMessage(DeviceMessage& deviceMessage, DeviceMessageWorkerData& deviceWorkerData, float& outRequeueDelay)
{
	assert(false);

	return true;
}
