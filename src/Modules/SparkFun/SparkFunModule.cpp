// hopefully we can abstract some of the python venv stuff into here
// rather than having to hardcode paths into the shebang of the .py files

#include "Modules/SparkFun/SparkFunModule.h"
#include "Modules/SparkFun/SparkFunSources.h"
#include "Modules/Media/MediaModule.h"
#include "Modules/Wheel/WheelModule.h"
#include "Device/Refresh.h"
#include "Loader/Main.h"
#include "Util/Profile.h"
#include <time.h>
#include <unistd.h>
#include <thread>

REGISTER_MODULE_FACTORY(SparkFun, SparkFunModule, SparkFunModule);

// small display is 16x2
// large display is 20x4
#define LARGE_DISPLAY

#ifdef LARGE_DISPLAY
	constexpr int LCDWidth = 20;
#else
	constexpr int LCDWidth = 16;
#endif

SparkFunModule* SparkFunModule::gThis = nullptr;

constexpr int Twist_ID       = 63;
constexpr int RedButton_ID   = 111;
constexpr int GreenButton_ID = 112;
constexpr int TempDevice_ID = 119;
constexpr int LCDDevice_ID = 114;

// by exposing this, we can detect it and shortcut it
const char* SparkFunModule::gPythonScriptPath = "./scripts/sparkfun/client.py";

//#define DEBUG_LCDSPAM

//
// SparkFunHelper
//

// TODO: some way of indicating the child task should be killed with the parent task
// atexit() wasn't triggered when we are killed from the debugger
static const char* gKillCmd = "killall server.py"; // not ideal being unpathed

static const char* gChildArgs[] = 
{
	"./scripts/sparkfun/server.py",
	#ifdef LARGE_DISPLAY
	"-w", "20", "-h", "4",
	#else
	"-w", "16", "-h", "2",
	#endif

	nullptr,
};
// - prior to the helper, the worker thread fired Bangs which ran Exec()
//   while the main thread fought it by sending other commands.
//   i observed garbage on the lcd and assumed this was the cause
// - however with this code, we use mutexes to make sure we 
//   - don't run two 'client' commands at the same time
//   - also don't run anything blocking on the main thread
// - however, we still get the display noise
//   it turns out that changing the lcd lum
//   trashes existing text on the display (confirmed in python)
// - i explored doing the lum set and the text set together
//   (from the thread's callback) but this just reduces the lcd lum
//   update rate to a second and tbh doesn't solve the corruption anyway
// - it's at least now right, even if it didn't help :P
class SparkFunHelper
{
public:
	SparkFunHelper()
		: mThread(&SparkFunHelper::ThreadFunc, this)
	{
	}

	~SparkFunHelper()
	{
		printf("SparkFunHelper: waiting for thread to finish\n");
		{
			std::lock_guard<std::mutex> lock(mStateMutex);
			mQuit = true;
		}
		mThread.join();
		printf("SparkFunHelper: thread finished\n");
	}

	// State
	void SetState(const SparkFunState& State)
	{
		std::lock_guard<std::mutex> lock(mStateMutex);
		mState = State;
	}

	// Callback: we'd like to register a callback function.
	// that callback will be fired on *our* mThread
	// (placement of that code is largely historical)
	typedef void (*Callback)(const SparkFunState& state);
	void SetCallback(Callback callback) { mCallback = callback; }

	// ClientExec(): allows other things to call 'client',
	// but the mutex ensures nothing else is calling it
	int ClientExec(const char* cmd, bool mute, Exec::TStringArray* outStrings)
	{
		std::lock_guard<std::mutex> lock(mClientMutex);

		return Exec::Run(cmd, mute, outStrings);
	}

	std::mutex& GetClientMutex()
	{
		return mClientMutex;
	}

private:
	// only exists for parity with SetState()
	void GetState(SparkFunState& outState)
	{
		std::lock_guard<std::mutex> lock(mStateMutex);
		outState = mState;
	}

	void ThreadFunc()
	{
		pthread_setname_np(pthread_self(), "SparkFunHelper");

		while(!mQuit)
		{
			constexpr int LCDRefreshDelayMS = 300; // this can be 1 second, but the 'twist' control feels more responsive if it's lower
			std::this_thread::sleep_for(std::chrono::milliseconds(LCDRefreshDelayMS));

			// copy state to local, with minimal lock
			SparkFunState newState;
			GetState(newState);

			// now run the callback
			{
				std::lock_guard<std::mutex> lock(mClientMutex);
				(mCallback)(newState);
			}
		}
	}

	// thread
	std::thread mThread;
	bool mQuit = false;

	// any state access is guarded by mStateMutex
	std::mutex mStateMutex;
	SparkFunState mState;

	Callback mCallback;

	// anything external which needs to interact with the client, should lock this mutex first
	// ie. mutex is shared by our thread and <the caller thread; in this case MessageWorker>
	std::mutex mClientMutex;
} *gHelper = nullptr;

//
// SparkFunModule
//

SparkFunModule::SparkFunModule(const InitParams& initParams)
	: Module(initParams)
	, mServer(gChildArgs, gKillCmd) // TODO: rename from mServer, eg. mDevicesServer
	, mTransientConfig(initParams.mTransientConfig)
{
	RegisterForTick(initParams.mRefreshHandler, SparkFun_UpdateFrequency);

	gThis = this;
	mMedia = ModuleRegistry::Static_Find<MediaModule>();

	printf("SparkFun: waiting for server\n");
	sleep(1);
	if (!mServer.IsRunning())
	{
		printf("SparkFun: failed to start server\n");
		exit(1);
	}
	else
	{
		printf("SparkFun: server launched successfully\n");
	}

	// helper
	// re globals: since Bangs are static methods, either 'this' or the SparkFunThread need to be static
	assert(!gHelper);
	gHelper = new SparkFunHelper;
	gHelper->SetCallback(&SparkFunModule::Helper_ThreadCallback);

	// register bangs
	Exec::RegisterBang("sparkfun_getlum", Bang_GetLum);
	Exec::RegisterBang("sparkfun_setlum", Bang_SetLum);

	LoadDevices(initParams.mModuleReader.GetSections());
}

SparkFunModule::~SparkFunModule()
{
	assert(gHelper);
	delete gHelper;
	gHelper = nullptr;

	gThis = nullptr;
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
		def.mScriptPath = gPythonScriptPath;
		def.mName = "sfButton";
		def.mSuffix = "buttons";
		def.mNodeFactoryFunc = &SparkFunModule::Static_GenericNodeFactoryFunc;
		mDefs.push_back(def);

		sources.push_back(mButtonSource = ScriptSource::Create<SparkFunScriptSource>(secretsConfig, def.CreateSection()));
	}

	{
		ScriptDef def;
		def.mScriptPath = gPythonScriptPath;
		def.mName = "sfTwist";
		def.mSuffix = "twists";
		def.mNodeFactoryFunc = &SparkFunModule::Static_GenericNodeFactoryFunc;
		mDefs.push_back(def);		

		sources.push_back(mTwistSource = ScriptSource::Create<SparkFunScriptSource>(secretsConfig, def.CreateSection()));
	}

	{
		ScriptDef def;
		def.mScriptPath = gPythonScriptPath;
		def.mName = "sfTemp";
		def.mSuffix = "temps";
		def.mNodeFactoryFunc = &SparkFunModule::Static_GenericNodeFactoryFunc;
		mDefs.push_back(def);		

		sources.push_back(mTempSource = ScriptSource::Create<SparkFunScriptSource>(secretsConfig, def.CreateSection()));
	}

	{
		ScriptDef def;
		def.mScriptPath = gPythonScriptPath;
		def.mName = "sfLCD";
		def.mSuffix = "lcds";
		def.mNodeFactoryFunc = &SparkFunModule::Static_GenericNodeFactoryFunc;
		mDefs.push_back(def);		

		sources.push_back(mLCDSource = ScriptSource::Create<SparkFunScriptSource>(secretsConfig, def.CreateSection()));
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

	RegisterButtons(refresh);

	mTempDevice = (SparkFunScriptDevice*)mTempSource->CreateDevice();
	mTempDevice->mIniID = std::to_string(TempDevice_ID);
	refresh.AddDeviceRefreshable(this, SparkFun_UpdateFrequency, mTempSource, mTempDevice);

	mLCDDevice = (SparkFunScriptDevice*)mLCDSource->CreateDevice();
	mLCDDevice->mIniID = std::to_string(LCDDevice_ID);
	refresh.AddDeviceRefreshable(this, SparkFun_UpdateFrequency, mLCDSource, mLCDDevice);
}

void SparkFunModule::DestroyMainWindow()
{
	RefreshHandler::Static_RemoveRefreshable(this);

	delete mTempDevice;
	delete mLCDDevice;
}

std::mutex& SparkFunModule::Static_GetClientMutex()
{
	return gHelper->GetClientMutex();
}

void SparkFunModule::RefreshStarted()
{
}

void SparkFunModule::RefreshComplete(Device* sourceDevice, bool applyResults)
{
	if (sourceDevice == nullptr)
	{
		printf("this shouldn't happen\n");
	}
	else if (!applyResults)
	{
		// imperfect, but avoids some errors
	}
	else if (mTempDevice && mTempDevice->IDMatches(sourceDevice))
	{
		SparkFunScriptDevice* buttonDevice = (SparkFunScriptDevice*)sourceDevice;

		char tempText[256];
		sprintf(tempText, "%.02fc", buttonDevice->mValue.Get());

		mState.mTempText = tempText;
	}
	else if (mLCDDevice && mLCDDevice->IDMatches(sourceDevice))
	{
		mLCDDevice->RefreshFrom(*sourceDevice);
	}
#if 0	
	else if (mRedButton && mRedButton->IDMatches(sourceDevice))
	{
		mRedButton->RefreshFrom(*sourceDevice);
	}
	else if (mGreenButton && mGreenButton->IDMatches(sourceDevice))
	{
		mGreenButton->RefreshFrom(*sourceDevice);
	}
#else
	else
		UpdateDevice(sourceDevice);
#endif
}

void SparkFunModule::Main_Tick()
{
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

			mState.mTimeText = timeBuffer;
		}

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

		{
			mState.mDetail.resize(LCDWidth, ' ');

			std::string twist;
			if (WheelModule* wheel = ModuleRegistry::Static_Find<WheelModule>())
			{
				twist = wheel->GetText(LCDWidth);
				//twist.resize(40);
			}

			mState.mTwistText = twist;
		}

		gHelper->SetState(mState);
	}
}

void SparkFunModule::Worker_Tick()
{
	
}

void SparkFunModule::Helper_ThreadCallback(const SparkFunState& state)
{
	// update text
	char cmdBuffer[256];
#ifdef LARGE_DISPLAY
	constexpr size_t detailWidth = LCDWidth;
	sprintf(cmdBuffer, "%s set lcds %d text \"%s     %7s%s%-.*s%s\"", 
		gPythonScriptPath,
		LCDDevice_ID,
		state.mTimeText.c_str(),
		/*tempText,*/state.mTempText.c_str(),
		state.mMPDText.c_str(),
		detailWidth,
		state.mDetail.c_str(),
		state.mTwistText.c_str());
#else
	sprintf(cmdBuffer, "%s set lcds %d text \"%s %7s%s\"", 
		gPythonScriptPath,
		LCDDevice_ID,
		state.mTimeText.c_str(),
		/*tempText,*/state.mTempText.c_str(),
		state.mMPDText.c_str());
#endif
	system(cmdBuffer);
}

//
// lum
//

// called from MessageWorker (MessageWorker::ServiceQueue -> RefreshHandler:::Worker_HandleMessage -> Sliders::Worker_HandleMessage)
int SparkFunModule::Bang_GetLum(const char* args, Exec::TStringArray* outStrings)
{
	// read value cached in our 'Device*' (no attempt has been made to ensure it's "valid" yet, caller doesn't handle that anyway)
	float lum = 0;
	if (gThis && gThis->mLCDDevice)
		lum = gThis->mLCDDevice->mValue.Get();

	// write to output
	char lumStr[64];
	sprintf(lumStr, "%.02f", lum);
	outStrings->push_back(lumStr);
	return 0;
}

bool SetState(const char* type, const int ID, const char* param, const char* value)
{
	char cmd[512];
	sprintf(cmd, "%s set %s %d %s %s", SparkFunModule::gPythonScriptPath, type, ID, param, value);
	return gHelper->ClientExec(cmd, true, nullptr);
}

// *generally* called from MessageWorker (MessageWorker::ServiceQueue -> RefreshHandler:::Worker_HandleMessage -> Sliders::Worker_UpdateState)
// there also a call on startup
int SparkFunModule::Bang_SetLum(const char* args, Exec::TStringArray* outStrings)
{
	// update cached value
	if (gThis && gThis->mLCDDevice)
	{
		float value = atof(args);
		gThis->mLCDDevice->mValue.Set(value);
	}

	// should Script have something like 'send event'? or maybe we bind our property somehow?
	bool ret = SetState("lcds", LCDDevice_ID, "value", args);

	return ret;
}

//
// buttons
//

void SparkFunModule::LoadDevices(const std::vector<ConfigFileSection>& sections)
{
	for(const ConfigFileSection& section : sections)
		if (section.m_name == "SparkFun")
		{
			LoadedDevice def;
			def.mSourceName = section.GetMandatoryValue("source");
			def.mDeviceName = section.GetMandatoryValue("device");
			if (const char* cmd = section.GetValue("initCmd"))
				def.mInitCmd = cmd;
			if (const char* cmd = section.GetValue("clickCmd"))
				def.mClickCmd = cmd;
			if (const char* cmd = section.GetValue("twistCmd"))
				def.mTwistCmd = cmd;
			mLoadedDevices.push_back(def);
		}
}

void SparkFunModule::RegisterButtons(RefreshHandler& refresh)
{
#if 0	
	Exec::RegisterBang("is_camera_switch_enabled", Bang_IsCameraSwitchEnabled);
#endif

#if 1
	std::vector<Source*> sources;
	sources.push_back(mTwistSource);
	sources.push_back(mButtonSource);

	for(LoadedDevice& dev : mLoadedDevices)
	{
		Source* source = nullptr;
		for(Source* iterSource : sources)
			if (iterSource->GetName() == dev.mSourceName)
				source = iterSource;
		assert(source);

		SparkFunScriptDevice* device = (SparkFunScriptDevice*)source->CreateDevice();
		device->mIniID = dev.mDeviceName;
		refresh.AddDeviceRefreshable(this, SparkFun_UpdateFrequency, source, device);
		dev.mDevice = device;

		#if 0
		// TODO: fix when we remove hardcoded bangs
		if (dev.mDeviceName == std::to_string(RedButton_ID))
			mRedButton = device;
		#endif
	}

	#if 0
	Exec::RegisterBang("camera_event", Bang_CameraEvent);
	Exec::RegisterBang("redClicked", Bang_RedClicked);
	Exec::RegisterBang("greenClicked", Bang_GreenClicked);
	#endif

	Exec::RegisterBang("sf_set", Bang_Set);
	Exec::RegisterBang("sf_toggle", Bang_Toggle);
	Exec::RegisterBang("sf_get", Bang_Get);
	Exec::RegisterBang("sf_flipped_get", Bang_FlippedGet);

	for(LoadedDevice& dev : mLoadedDevices)
		if (dev.mDevice && dev.mInitCmd.size())
			Exec::Run(dev.mInitCmd.c_str(), true);
#else
	mTwist = (SparkFunScriptDevice*)mTwistSource->CreateDevice();
	mTwist->mIniID = std::to_string(Twist_ID);
	refresh.AddDeviceRefreshable(this, SparkFun_UpdateFrequency, mTwistSource, mTwist);
	Exec::RegisterBang("camera_event", Bang_CameraEvent);

	mRedButton = (SparkFunScriptDevice*)mButtonSource->CreateDevice();
	mRedButton->mIniID = std::to_string(RedButton_ID);
	refresh.AddDeviceRefreshable(this, SparkFun_UpdateFrequency, mButtonSource, mRedButton);
	Exec::RegisterBang("redClicked", Bang_RedClicked); // bit weird: tie to event generated from yaml node
	SetState("buttons", RedButton_ID, "bri", "0.005"); // default was 100, aka 0.4

	mGreenButton = (SparkFunScriptDevice*)mButtonSource->CreateDevice();
	mGreenButton->mIniID = std::to_string(GreenButton_ID);
	refresh.AddDeviceRefreshable(this, SparkFun_UpdateFrequency, mButtonSource, mGreenButton);
	Exec::RegisterBang("greenClicked", Bang_GreenClicked);
#endif	
}

void SparkFunModule::UpdateDevice(Device* sourceDevice)
{
	for(LoadedDevice& dev : mLoadedDevices)
		if (dev.mDevice->IDMatches(sourceDevice))
		{
			dev.mDevice->RefreshFrom(*sourceDevice);
			SparkFunUILayoutNode::Static_ParseEvents("plap", dev.mDevice, dev.mClickCmd.c_str(), dev.mTwistCmd.c_str());
		}
}

int SparkFunModule::Bang_Set(const char* args, Exec::TStringArray* outStrings)
{
	std::string tmpArgs(args);
	char* cArgs = const_cast<char*>(tmpArgs.c_str());

	const char* delimit = " ";
	const char* deviceType = strtok(cArgs, delimit);
	const char* deviceID = strtok(nullptr, delimit);
	const char* param = strtok(nullptr, delimit);
	const char* value = strtok(nullptr, delimit);

	SetState(deviceType, atoi(deviceID), param, value);

	return 0;
}

// TODO: less heavily based around the assumption it's dealing with a flag!
int SparkFunModule::Bang_Toggle(const char* args, Exec::TStringArray* outStrings)
{
	int ret = gThis->Get(args, outStrings, false);

	std::string newArgs(args);
	newArgs += " ";
	newArgs += std::to_string(ret); // we'd expect to flip this, but because it's an exit code we pass it through as is

	return Bang_Set(newArgs.c_str(), nullptr);
}

int SparkFunModule::Get(const char* args, Exec::TStringArray* outStrings, bool flip)
{
	std::string tmpArgs(args);
	char* cArgs = const_cast<char*>(tmpArgs.c_str());

	const char* delimit = " ";
	const char* deviceType = strtok(cArgs, delimit);
	const char* deviceID = strtok(nullptr, delimit);
	const char* param = strtok(nullptr, delimit);

	// TODO: horrible workaround for disparity between ScriptDef.mName and ScriptDef.mSuffix
	// which iirc largely exists because i wasn't sure 'buttons' was unique enough, maybe from pre UILayoutNode
	if (!strcmp(deviceType, "buttons"))
		deviceType = "sfButton";

	for(LoadedDevice& dev : mLoadedDevices)
	{
		if (dev.mSourceName == deviceType && dev.mDeviceName == deviceID)
		{
			SparkFunScriptDevice* device = dev.mDevice;
			// TODO: iterate with reflection, with awareness of non-string types
			if (!strcmp(param, "flag"))
			{
				bool state = device->mFlag.Get();
				if (flip)
					state = !state;
				// follow exit code rules, 0=continue execution, anything else=error
				return (state) ? 0 : 1;
			}
		}
	}

	return 0;
}

int SparkFunModule::Bang_Get(const char* args, Exec::TStringArray* outStrings)
{
	return gThis->Get(args, outStrings, false);
}

int SparkFunModule::Bang_FlippedGet(const char* args, Exec::TStringArray* outStrings)
{
	return gThis->Get(args, outStrings, true);
}

#if 0
int SparkFunModule::Bang_CameraEvent(const char* args, Exec::TStringArray* outStrings)
{
	gThis->CameraEvent();

	return 0;
}

int SparkFunModule::Bang_IsCameraSwitchEnabled(const char* args, Exec::TStringArray* outStrings)
{
	// red light off, continue chain
	if (gThis->mRedButton->mFlag.Get() == false)
		return 0;

	// red light on: return error, ie. abort
	return 1;
}

void SparkFunModule::CameraEvent()
{
	// enable green (yeah these feel like they should go via our (derived) Source)
	SetState("buttons", GreenButton_ID, "flag", "1");
}

int SparkFunModule::Bang_RedClicked(const char* args, Exec::TStringArray* outStrings)
{
	// toggle red
	bool muteEvents = gThis->mRedButton->mFlag.Get();
	muteEvents = !muteEvents;
	SetState("buttons", RedButton_ID,   "flag", muteEvents ? "1" : "0");

	// clear green
	SetState("buttons", GreenButton_ID, "flag", "0");

	return 0;
}

int SparkFunModule::Bang_GreenClicked(const char* args, Exec::TStringArray* outStrings)
{
	// clear green
	SetState("buttons", GreenButton_ID, "flag", "0");

	return 0;
}
#endif
