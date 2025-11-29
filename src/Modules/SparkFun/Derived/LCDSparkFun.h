#pragma once
#include "common.h"
#include "Modules/SparkFun/SparkFunSources.h"
#include "Modules/Media/MediaModule.h"
#include "Modules/Wheel/WheelModule.h"

//#define DEBUG_LCDSPAM

struct LCDEventSparkFunScriptDevice : public SparkFunScriptDevice
{
	static constexpr const char* Static_SourceName = "sfLCD";

	LCDEventSparkFunScriptDevice(DeviceFactory* owner) : SparkFunScriptDevice(owner) {}

	virtual THash GetType() const override { return 'sfLC'; }
	virtual void Reflect(Reflectable::Data& data) const override
	{
		SparkFunScriptDevice::Reflect(data);
		_Add(data, "value",  &mValue,  PropertyDef::Flag_Script); 
		_Add(data, "text",   &mText,   PropertyDef::Flag_Script); 
	}

	// properties
	FloatPropertyData mValue; // tbh 'bri' would be more sensible
	FixedStringPropertyData mText;
};

class LCDEventSparkFunScriptSource : public SparkFunScriptSource
{
public:
	LCDEventSparkFunScriptSource(const SecretsReader& secretsConfig) : SparkFunScriptSource(secretsConfig) { }
	virtual Device* CreateDevice() override { return new LCDEventSparkFunScriptDevice(this); }

	// lcdIsLarge and lcdWidth should probably be stored inside this class ultimately
	void Main_PopulateState(SparkFunState& state, MediaModule* media, const bool lcdIsLarge, const int lcdWidth)
	{
		{
			time_t timer = time(NULL);
			struct tm* tm_info = localtime(&timer);
			char timeBuffer[64];
			strftime(timeBuffer, sizeof(timeBuffer), "%H:%M:%S", tm_info);

			#ifdef DEBUG_LCDSPAM
			static int foo = 0;
			foo++;
			timeBuffer[0] = (foo % 26) + 'A';
			#endif

			state.mTimeText = timeBuffer;
		}

		{
			char mpdText[256] = { 0 };
			if (media)
			{
				const MediaPlayerModule::State& mpdState = media->GetPlayer().GetState();

				unsigned curr = mpdState.mTimeSecsCur;
				int curr_track = mpdState.mTrackCur;
				int num_tracks = mpdState.mTrackMax;

				if (lcdIsLarge)
					sprintf(mpdText, "%02d/%02d    %s  %4dm%02ds", 
						curr_track >=0 ? (curr_track + 1) : curr_track, num_tracks,
						mpdState.mIsPlaying ? ">" : "\\\"", // we can't print quote or pipe for shell reasons
						curr / 60, curr % 60);
				else
					sprintf(mpdText, "%02d/%02d %s %4dm%02ds", 
						curr_track >=0 ? (curr_track + 1) : curr_track, num_tracks,
						mpdState.mIsPlaying ? ">" : "\\\"", // we can't print quote or pipe for shell reasons
						curr / 60, curr % 60);

				state.mMPDText = mpdText;
				state.mDetail = mpdState.mDetail;
			}
		}

		{
			state.mDetail.resize(lcdWidth, ' ');

			std::string twist;
			if (WheelModule* wheel = ModuleRegistry::Static_Find<WheelModule>())
			{
				twist = wheel->GetText(lcdWidth);
				//twist.resize(40);
			}

			state.mTwistText = twist;
		}		
	}

	void Helper_Format(const SparkFunState& state, std::string& output, const bool lcdIsLarge, const int lcdWidth)
	{
		// update text
		char buffer[256];
		if (lcdIsLarge)
		{
			size_t detailWidth = lcdWidth;
			sprintf(buffer, "%s     %7s%s%-.*s%s", 
				// 1
				state.mTimeText.c_str(),
				state.mTempText.c_str(),

				// 2
				state.mMPDText.c_str(),

				// 3
				detailWidth,
				state.mDetail.c_str(),

				// 4
				state.mTwistText.c_str());
		}
		else
		{
			sprintf(buffer, "%s %7s%s", 
				// 1
				state.mTimeText.c_str(),
				state.mTempText.c_str(),

				// 2
				state.mMPDText.c_str());
		}
		output = buffer;
	}

private:
};
