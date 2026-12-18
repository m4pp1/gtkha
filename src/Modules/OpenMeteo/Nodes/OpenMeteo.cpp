#include "Modules/OpenMeteo/Nodes/OpenMeteo.h"
#include "Modules/OpenMeteo/OpenMeteoModule.h"
#include "Modules/OpenMeteo/Weather.h"
#include "Modules/OpenMeteo/WeatherDescriptions.h"
#include "Device/Message/DeviceMessage.h"
#include "Device/Message/DeviceMessageWorkerData.h"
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
				assertm(input, "%s: failed to load\n", name);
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
// WeatherArray
//

void WeatherArray::Worker_Refresh(std::recursive_mutex& mutex)
{
	OpenMeteoModule& mod = ModuleRegistry::Static_FindRef<OpenMeteoModule>();
	const OpenMeteoModule::Details& details = mod.GetDetails();

	std::vector<WeatherState> datas;
	GetWeatherData(details.mLat, details.mLon, datas);

	std::lock_guard<std::recursive_mutex> lock(mutex);
	mWeather.clear();
	if (datas.size())
	{
		for(const WeatherState& weatherIn : datas)
		{
			Weather weatherOut;

			const char* time = weatherIn.mValue[(int)EWeatherStat::Time].c_str();
			if (const char* t = strchr(time, 'T'))
				weatherOut.mTime = t + 1;

			weatherOut.mTemp       = atof(weatherIn.mValue[(int)EWeatherStat::TempActual].c_str());
			weatherOut.mIsDay      = weatherIn.mIsDay;
			weatherOut.mRainChance = atof(weatherIn.mValue[(int)EWeatherStat::RainChance].c_str());
			weatherOut.mWMOCode    = atof(weatherIn.mValue[(int)EWeatherStat::WMOCode].c_str());
			weatherOut.mWeatherName= GetWeatherDescription(weatherOut.mWMOCode, weatherIn.mIsDay);

			mWeather.push_back(weatherOut);
		}
	}
}

//
// base
//

OpenMeteoBaseUILayoutNode::OpenMeteoBaseUILayoutNode()
	: UILayoutNode()
{
	mIsDynamic = true;
}

void OpenMeteoBaseUILayoutNode::Worker_InternalRefresh()
{
	mWeatherArray.Worker_Refresh(mDataMutex);
}

//
// simple
//

void OpenMeteoSimpleUILayoutNode::InternalCreateControls(UIFactory* uiFactory)
{
	mLabel = uiFactory->CreateLabel();
	mLabel->mSizeX.Set(80);
}

void OpenMeteoSimpleUILayoutNode::ManuallyCopyNonPropertyDataToUIControls()
{
	if (mWeatherArray.HasData())
	{
		const Weather& current = mWeatherArray.mWeather[0];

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
// large
//

OpenMeteoLargeUILayoutNode::OpenMeteoLargeUILayoutNode()
	: OpenMeteoBaseUILayoutNode()
{
	mPackingForParent.mFill = true;
}

void OpenMeteoLargeUILayoutNode::InternalCreateControls(UIFactory* uiFactory)
{
	UIBoxContainer::Setup hSetup(0, true);
	for(int i = 0; i < MaxBand; ++i)
	{
		Band& band = mBand[i];

		band.mTime = uiFactory->CreateLabel(UILabel::EEllipsize::None, EAlignment::Center);

		band.mImage = uiFactory->CreateImage();

		band.mState = uiFactory->CreateLabel(UILabel::EEllipsize::Start, EAlignment::Center);

		UIBoxContainer::Setup vSetup;
		vSetup.AddChild(band.mTime,  false, false, 5);
		vSetup.AddChild(band.mImage, false, false, 5);
		vSetup.AddChild(band.mState, false, false, 5);
		band.mVertical = uiFactory->CreateBoxContainer(EOrientation::Vertical, &vSetup);

		UIFrameContainer::Setup fSetup;
		fSetup.AddChild(band.mVertical);
		band.mFrame = uiFactory->CreateFrameContainer(&fSetup);

		hSetup.AddChild(band.mFrame, true, true, 5);
	}

	mHorizontal = uiFactory->CreateBoxContainer(EOrientation::Horizontal, &hSetup);

	mHorizontal->mParentFill = true;
}

void OpenMeteoLargeUILayoutNode::ManuallyCopyNonPropertyDataToUIControls()
{
	for(int i = 0; i < MaxBand; ++i)
	{
		// TODO: we're writing to locals from a const method, this is only possible because i've marked the member mutable.
		// really we should be updating the data somewhere else and merely copying it to the controls here.
		Band& band = mBand[i];

		if (i < mWeatherArray.mWeather.size())
		{
			const Weather& weather = mWeatherArray.mWeather[i];

			char text[256];
			sprintf(text, "%s", weather.mTime.c_str());
			band.mTime->mLabel.Set(text);

			#if 0
			sprintf(text, "%s\n%.01fc - %d%%", 
				weather.mWeatherName.c_str(), 
				weather.mTemp, (int)weather.mRainChance);
			#else
			sprintf(text, "%.01fc\n%d%%", 
				weather.mTemp, (int)weather.mRainChance);
			#endif
			band.mState->mLabel.Set(text);

			gUIMain->CopyToImage(*band.mImage, OpenMeteoIcons::gPixBuf[weather.mWMOCode][weather.mIsDay]);
		}
		else
		{
			band.mTime->mLabel.Set("no data");
			//band.mImage->mPixBuf = nullptr;
			band.mState->mLabel.Set("");
		}
	}
}
