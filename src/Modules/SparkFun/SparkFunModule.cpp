// hopefully we can abstract some of the python venv stuff into here
// rather than having to hardcode paths into the shebang of the .py files

#include "Modules/SparkFun/SparkFunModule.h"
#include "Modules/SparkFun/SparkFunSources.h"
#include "Modules/Media/MediaModule.h"
#include "Device/Refresh.h"
#include <time.h>
#include <unistd.h>
#include <thread>
#include <mutex>

REGISTER_MODULE_FACTORY(SparkFun, SparkFunModule, SparkFunModule);

// small display is 16x2
// large display is 20x4
#define LARGE_DISPLAY

float SparkFunModule::gLum = 0.1f;
bool  SparkFunModule::gLumDirty = false;

constexpr int TempDevice_ID = 119;
constexpr int LCDDevice_ID = 114;

SparkFunModule::SparkFunModule(const InitParams& initParams)
	: Module(initParams)
	, mTransientConfig(initParams.mTransientConfig)
{
	RegisterForTick(initParams.mRefreshHandler);

	mMedia = ModuleRegistry::Static_Find<MediaModule>();

	// register bangs
	Exec::RegisterBang("sparkfun_getlum", Bang_GetLum);
	Exec::RegisterBang("sparkfun_setlum", Bang_SetLum);
}

SparkFunModule::~SparkFunModule()
{
}

UILayoutNode* SparkFunModule::Static_GenericNodeFactoryFunc(const ScriptDef& def, const HNode* hNode, LayoutNode* parentLayoutNode, const LayoutNodeInitData& init)
{
	SparkFunUILayoutNode::SparkFunLayoutNodeInitData sfInit(init, def.mName);
	return parentLayoutNode->CreateChild<SparkFunUILayoutNode>(hNode, sfInit);
}

void SparkFunModule::AddSources(const SecretsReader& secretsConfig, std::vector<Source*>& sources)
{
	// possibly we could load this from modules.ini files, but we lose the ability to specify node factory and derived ScriptSource.
	// it's also possible we could replace ScriptSource with another loader which creates the reflected struct dynamically (still deriving Device).
	// below is a reasonable start though

	{
		ScriptDef def;
		def.mScriptPath = "./scripts/sparkfun/buttons.py";
		def.mName = "sfButton";
		def.mNodeFactoryFunc = &SparkFunModule::Static_GenericNodeFactoryFunc;
		mDefs.push_back(def);

		sources.push_back(ScriptSource::Create<ButtonScriptSource>(secretsConfig, def.CreateSection()));
	}

	{
		ScriptDef def;
		def.mScriptPath = "./scripts/sparkfun/twists.py";
		def.mName = "sfTwist";
		def.mNodeFactoryFunc = &SparkFunModule::Static_GenericNodeFactoryFunc;
		mDefs.push_back(def);		

		sources.push_back(ScriptSource::Create<ButtonScriptSource>(secretsConfig, def.CreateSection()));
	}

	{
		ScriptDef def;
		def.mScriptPath = "./scripts/sparkfun/temps.py";
		def.mName = "sfTemp";
		def.mNodeFactoryFunc = &SparkFunModule::Static_GenericNodeFactoryFunc;
		mDefs.push_back(def);		

		sources.push_back(mTempSource = ScriptSource::Create<ButtonScriptSource>(secretsConfig, def.CreateSection()));
	}

	{
		ScriptDef def;
		def.mScriptPath = "./scripts/sparkfun/lcds.py";
		def.mName = "sfLCD";
		def.mNodeFactoryFunc = &SparkFunModule::Static_GenericNodeFactoryFunc;
		mDefs.push_back(def);		

		sources.push_back(mLCDSource = ScriptSource::Create<ButtonScriptSource>(secretsConfig, def.CreateSection()));
	}
}

bool SparkFunModule::CreateUINode(const HNode* hNode, LayoutNode* parentLayoutNode, const LayoutNodeInitData& init, const bool bTest, UILayoutNode** outNode)
{
	for(const ScriptDef& def : mDefs)
	{
		if (hNode->mName == def.mName)
		{
			if (!bTest)
				*outNode = def.mNodeFactoryFunc(def, hNode, parentLayoutNode, init);

			return true;
		}
	}

	return false;
}

void SparkFunModule::InitMainWindow(const InitMainWindowState& initMainWindowState)
{
	RefreshHandler& refresh = RefreshHandler::Static_Get();

	mTempDevice = mTempSource->CreateDevice();
	mTempDevice->mIniID = std::to_string(TempDevice_ID);
	refresh.AddDeviceRefreshable(this, 1.0f, mTempSource, mTempDevice);

	mLCDDevice = mLCDSource->CreateDevice();
	mLCDDevice->mIniID = std::to_string(LCDDevice_ID);
	refresh.AddDeviceRefreshable(this, 1.0f, mLCDSource, mLCDDevice);
}

void SparkFunModule::DestroyMainWindow()
{
	RefreshHandler::Static_RemoveRefreshable(this);

	delete mTempDevice;
	delete mLCDDevice;
}

void SparkFunModule::RefreshStarted()
{
	if (gLumDirty)
	{
		printf("writing gLum=%.02f\n", gLum);

		char cmdBuffer[256];
		sprintf(cmdBuffer, "./scripts/sparkfun/lcds.py set %d value %.02f", LCDDevice_ID, gLum);
		system(cmdBuffer);

		gLumDirty = false;
	}
}

void SparkFunModule::RefreshComplete(Device* sourceDevice, bool applyResults)
{
	if (sourceDevice->mIniID == mTempDevice->mIniID)
	{
		ButtonScriptDevice* buttonDevice = (ButtonScriptDevice*)sourceDevice;

		char tempText[256];
		sprintf(tempText, "%.02fc", buttonDevice->mValue.Get());

		mState.mTempText = tempText;
	}
	else if (sourceDevice->mIniID == mLCDDevice->mIniID)
	{
		ButtonScriptDevice* buttonDevice = (ButtonScriptDevice*)sourceDevice;

		gLum = buttonDevice->mValue.Get();
	}
}

void SparkFunModule::Worker_Tick()
{
	Helper_ThreadCallback(mState);
}

// see SparkFunHelper comment re: display noise when setting lum
void SparkFunModule::Main_Tick()
{
	{
		{
			time_t timer = time(NULL);
			struct tm* tm_info = localtime(&timer);
			char timeBuffer[64];
			strftime(timeBuffer, sizeof(timeBuffer), "%H:%M:%S", tm_info);

			mState.mTimeText = timeBuffer;
		}

		/* set elsewhere
		{
			char tempText[256];
			sprintf(tempText, "%.02fc", mTemp);

			mState.mTempText = tempText;
		}*/

		{
			char mpdText[256] = { 0 };
			if (mMedia)
			{
				const MediaPlayerModule::State& mpdState = mMedia->GetPlayer().GetState();

				unsigned curr = mpdState.mTimeSecsCur;
				int curr_track = mpdState.mTrackCur;
				int num_tracks = mpdState.mTrackMax;

				#ifdef LARGE_DISPLAY
				sprintf(mpdText, "%02d/%02d    %s  %4dm%02ds", 
					curr_track >=0 ? (curr_track + 1) : curr_track, num_tracks,
					mpdState.mIsPlaying ? ">" : "\\\"", // we can't print quote or pipe for shell reasons
					curr / 60, curr % 60);
				#else
				sprintf(mpdText, "%02d/%02d %s %4dm%02ds", 
					curr_track >=0 ? (curr_track + 1) : curr_track, num_tracks,
					mpdState.mIsPlaying ? ">" : "\\\"", // we can't print quote or pipe for shell reasons
					curr / 60, curr % 60);
				#endif

				mState.mMPDText = mpdText;
				mState.mDetail = mpdState.mDetail;
			}
		}
	}
}

void SparkFunModule::Helper_ThreadCallback(const SparkFunState& state)
{
	// update text
	char cmdBuffer[256];
#ifdef LARGE_DISPLAY
	constexpr size_t detailWidth = 40;
	sprintf(cmdBuffer, "./scripts/sparkfun/lcds.py set %d text \"%s     %7s%s%-.*s\"", 
		LCDDevice_ID,
		state.mTimeText.c_str(),
		state.mTempText.c_str(),
		state.mMPDText.c_str(),
		detailWidth,
		state.mDetail.c_str());
#else		
	sprintf(cmdBuffer, "./scripts/sparkfun/client.py set %d text \"%s %7s%s\"", 
		LCDDevice_ID,
		state.mTimeText.c_str(),
		temp,
		state.mMPDText.c_str());
#endif
	system(cmdBuffer);
}

// called from MessageWorker (MessageWorker::ServiceQueue -> RefreshHandler:::Worker_HandleMessage -> Sliders::Worker_HandleMessage)
int SparkFunModule::Bang_GetLum(const char* args, Exec::TStringArray* outStrings)
{
	char lumStr[64];
	sprintf(lumStr, "%.02f", gLum);
	outStrings->push_back(lumStr);

	return 0;
}

// *generally* called from MessageWorker (MessageWorker::ServiceQueue -> RefreshHandler:::Worker_HandleMessage -> Sliders::Worker_UpdateState)
// there also a call on startup
int SparkFunModule::Bang_SetLum(const char* args, Exec::TStringArray* outStrings)
{
	gLum = atof(args);
	gLumDirty = true;

	return 0;
}
