#pragma once
#include "common.h"
#include "Modules/SparkFun/SparkFunSources.h"
#include "Modules/SparkFun/SparkFunModule.h" // SparkFunState
#include "Modules/Media/MediaModule.h"
#include "Modules/Wheel/WheelModule.h"

//#define DEBUG_LCDSPAM

struct LCDEventSparkFunScriptDevice : public SparkFunScriptDevice
{
	static constexpr const char* Static_SourceName = "sfLCD";

	LCDEventSparkFunScriptDevice(DeviceFactory* owner) : SparkFunScriptDevice(owner) {}

	virtual THash GetType() const override { return 'sfLC'; }
	virtual void Reflect(Reflectable::TypeInfo& data) const override
	{
		SparkFunScriptDevice::Reflect(data);
		_Add(data, "value",  &mValue,  PropertyDef::Flag_Script); 
		_Add(data, "flag",   &mFlag,   PropertyDef::Flag_Script); 
		_Add(data, "text",   &mText,   PropertyDef::Flag_Script); 
	}

	// properties
	FloatPropertyData mValue; // tbh 'bri' would be more sensible
	BoolPropertyData mFlag;
	FixedStringPropertyData mText;
};

class LCDEventSparkFunScriptSource : public SparkFunScriptSource
{
public:
	// static config related methods, because we don't want to create Sources as early as module ctor
	// but we want to start up the server as soon as possible

	static void Static_LoadConfig(const ModuleSection& moduleConfig)
	{
		// small display is 16x2
		// large display is 20x4
		moduleConfig.GetMandatoryBool("largelcd", gLCDIsLarge);
		gLCDWidth  = gLCDIsLarge ? 20 : 16;
		gLCDHeight = gLCDIsLarge ? 4 : 2;
	}

	static void Static_AppendServerCmdline(std::vector<const char*>& args)
	{
		static char sw[32], sh[32]; // since we're passed a char* array, the data needs to be static
		sprintf(sw, "%d", gLCDWidth);
		sprintf(sh, "%d", gLCDHeight);

		args.push_back("-w");
		args.push_back(sw);
		args.push_back("-h");
		args.push_back(sh);
	}

	LCDEventSparkFunScriptSource(const SecretsReader& secretsConfig) : SparkFunScriptSource(secretsConfig) { }
	virtual Device* CreateDevice() override { return new LCDEventSparkFunScriptDevice(this); }

	// lcdIsLarge and lcdWidth should probably be stored inside this class ultimately
	void Main_PopulateState(SparkFunState& state, MediaModule* media)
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

				if (gLCDIsLarge)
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

				const char* invalid = "\"\'";
				// both mpv and mpd return utf8
				// - if nothing else this breaks the length calculation we do in the "%-.*s" formatting we do below
				// - but we also get incorrect characters, because the sparkfun can't trivially render them
				// there doesn't seem to be a simple conversion solution for all c++ versions, 
				// (and i don't really need this to be perfect)
				// so we'll go with the dumb option of just skipping anything outside the 7bit ascii range.
				state.mDetail.reserve(strlen(mpdState.mDetail) + 1);
				state.mDetail.clear();

				for (const unsigned char* c = (const unsigned char*)mpdState.mDetail; *c; c++)
				{
					// if top bit is set, we need to parse a utf8 sequence
					// see http://en.wikipedia.org/wiki/Utf-8#Description
					if (*c & 0x80)
					{
						// skip until we get 0x80 in the top two bits
						while(*c)
							if (((*c & 0xc0) != 0x80))
								c++;
							else
								break;
						// note: the data in 'c' isn't going to be useful either, so skip it
						if (*c)
							c++;
						// output a single '?'
						state.mDetail.push_back('?');
					}
					else
					{
						// further processing for things we can't easily pass through via the shell
						if (strchr(invalid, *c))
							state.mDetail.push_back('?');
						else
							state.mDetail.push_back(*c);
					}
				}
			}
		}

		{
			state.mDetail.resize(gLCDWidth, ' ');

			std::string twist;
			if (WheelModule* wheel = ModuleRegistry::Static_Find<WheelModule>())
			{
				twist = wheel->GetText(gLCDWidth);
				//twist.resize(40);
			}

			state.mTwistText = twist;
		}		
	}

	void Helper_Format(const SparkFunState& state, std::string& output)
	{
		// update text
		char buffer[256];
		if (gLCDIsLarge)
		{
			sprintf(buffer, "%s     %7s%s%-.*s%s", 
				// 1
				state.mTimeText.c_str(),
				state.mTempText.c_str(),

				// 2
				state.mMPDText.c_str(),

				// 3
				(size_t)gLCDWidth,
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
	static bool gLCDIsLarge;
	static int gLCDWidth;
	static int gLCDHeight;
};
