// hopefully we can abstract some of the python venv stuff into here
// rather than having to hardcode paths into the shebang of the .py files

#include "Modules/SparkFun/SparkFunModule.h"
#include "Modules/SparkFun/SparkFunSources.h"
#include "Modules/Media/MediaModule.h"
#include "Device/Refresh.h"
#include "Device/Derived/Sources/BasicDevice.h"
#include "Loader/Main.h"
#include "Util/Profile.h"
#include "Util/ListenServer.h"
#include <time.h>
#include <unistd.h>
#include <thread>

REGISTER_MODULE_FACTORY(SparkFun, SparkFunModule, SparkFunModule);

// small display is 16x2
// large display is 20x4
#define LARGE_DISPLAY

SparkFunModule* SparkFunModule::gThis = nullptr;
bool            SparkFunModule::gWritingLum = false;

constexpr int CameraServer_ListenPort = 60069;

constexpr int Twist_ID       = 63;
constexpr int RedButton_ID   = 111;
constexpr int GreenButton_ID = 112;
constexpr int TempDevice_ID = 119;
constexpr int LCDDevice_ID = 114;

#define USE_BUTTONS
#define USE_TEMPS
#define REFRESH_DEVICE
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
// SparkFunCameraListenServer
//

class SparkFunCameraListenServer : public ManualPollListenServer
{
public:
	SparkFunCameraListenServer(SparkFunModule& module)
		: ManualPollListenServer("CameraListenServer")
		, mModule(module)
	{
	}

protected:
	virtual void HandleAccept(int socket) override
	{
		mModule.CameraEvent();
	}

private:
	SparkFunModule& mModule;
};

//
// SparkFunModule
//

SparkFunModule::SparkFunModule(const InitParams& initParams)
	: Module(initParams)
	, mServer(gChildArgs, gKillCmd) // TODO: rename from mServer, eg. mDevicesServer
	, mCameraListenServer(new SparkFunCameraListenServer(*this))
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

	LoadMeterDefs();
}

SparkFunModule::~SparkFunModule()
{
	delete mCameraListenServer;
	mCameraListenServer = nullptr;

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

	#ifdef USE_BUTTONS
	{
		ScriptDef def;
		def.mScriptPath = "./scripts/sparkfun/client.py";
		def.mName = "sfButton";
		def.mSuffix = "buttons";
		def.mNodeFactoryFunc = &SparkFunModule::Static_GenericNodeFactoryFunc;
		mDefs.push_back(def);

		sources.push_back(mButtonSource = ScriptSource::Create<ButtonScriptSource>(secretsConfig, def.CreateSection()));
	}
	#endif

	{
		ScriptDef def;
		def.mScriptPath = "./scripts/sparkfun/client.py";
		def.mName = "sfTwist";
		def.mSuffix = "twists";
		def.mNodeFactoryFunc = &SparkFunModule::Static_GenericNodeFactoryFunc;
		mDefs.push_back(def);		

		sources.push_back(mTwistSource = ScriptSource::Create<ButtonScriptSource>(secretsConfig, def.CreateSection()));
	}

	#ifdef USE_TEMPS
	{
		ScriptDef def;
		def.mScriptPath = "./scripts/sparkfun/client.py";
		def.mName = "sfTemp";
		def.mSuffix = "temps";
		def.mNodeFactoryFunc = &SparkFunModule::Static_GenericNodeFactoryFunc;
		mDefs.push_back(def);		

		sources.push_back(mTempSource = ScriptSource::Create<ButtonScriptSource>(secretsConfig, def.CreateSection()));
	}
	#endif

	{
		ScriptDef def;
		def.mScriptPath = "./scripts/sparkfun/client.py";
		def.mName = "sfLCD";
		def.mSuffix = "lcds";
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

	RegisterButtons(refresh);

	#ifdef USE_TEMPS
	mTempDevice = (ButtonScriptDevice*)mTempSource->CreateDevice();
	mTempDevice->mIniID = std::to_string(TempDevice_ID);
	refresh.AddDeviceRefreshable(this, SparkFun_UpdateFrequency, mTempSource, mTempDevice);
	#endif

	mLCDDevice = (ButtonScriptDevice*)mLCDSource->CreateDevice();
	mLCDDevice->mIniID = std::to_string(LCDDevice_ID);
	refresh.AddDeviceRefreshable(this, SparkFun_UpdateFrequency, mLCDSource, mLCDDevice);

	AddMeterRefreshables();
}

void SparkFunModule::DestroyMainWindow()
{
	RefreshHandler::Static_RemoveRefreshable(this);

	RemoveMeterSources();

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
	#ifdef USE_TEMPS
	else if (sourceDevice->mIniID == mTempDevice->mIniID)
	{
		ButtonScriptDevice* buttonDevice = (ButtonScriptDevice*)sourceDevice;

		char tempText[256];
		sprintf(tempText, "%.02fc", buttonDevice->mValue.Get());

		mState.mTempText = tempText;
	}
	#endif
	else if (sourceDevice->mIniID == mLCDDevice->mIniID)
	{
		if (gWritingLum == false) // guard against 'refresh apply' during writes
		{
			mLCDDevice->RefreshFrom(*sourceDevice);
		}
	}
	#ifdef USE_BUTTONS
	else if (sourceDevice->mIniID == mRedButton->mIniID)
	{
		// TODO: something like gWritingLum, per button
		mRedButton->RefreshFrom(*sourceDevice);
	}
	else if (sourceDevice->mIniID == mGreenButton->mIniID)
	{
		mGreenButton->RefreshFrom(*sourceDevice);
	}
	#endif
}

void SparkFunModule::Main_Tick()
{
	TickListener();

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
			mState.mDetail.resize(20, ' ');

			std::string twist;
			if (mSelectedMeter >= 0 && mSelectedMeter < mMeters.size())
			{
				twist = mMeters[mSelectedMeter].Format();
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
	constexpr size_t detailWidth = 20;
	sprintf(cmdBuffer, "./scripts/sparkfun/client.py set lcds 114 text \"%s     %7s%s%-.*s%s\"", 
		state.mTimeText.c_str(),
		/*tempText,*/state.mTempText.c_str(),
		state.mMPDText.c_str(),
		detailWidth,
		state.mDetail.c_str(),
		state.mTwistText.c_str());
#else
	sprintf(cmdBuffer, "./scripts/sparkfun/client.py text \"%s %7s%s\"", 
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
	sprintf(cmd, "./scripts/sparkfun/client.py set %s %d %s %s", type, ID, param, value);
	return gHelper->ClientExec(cmd, true, nullptr);
}

// *generally* called from MessageWorker (MessageWorker::ServiceQueue -> RefreshHandler:::Worker_HandleMessage -> Sliders::Worker_UpdateState)
// there also a call on startup
int SparkFunModule::Bang_SetLum(const char* args, Exec::TStringArray* outStrings)
{
	gWritingLum = true;

	// update cached value
	if (gThis && gThis->mLCDDevice)
	{
		float value = atof(args);
		gThis->mLCDDevice->mValue.Set(value);
	}

	// should Script have something like 'send event'? or maybe we bind our property somehow?
	bool ret = SetState("lcds", LCDDevice_ID, "value", args);

	gWritingLum = false;

	return ret;
}

//
// buttons
//

void SparkFunModule::RegisterButtons(RefreshHandler& refresh)
{
	bool ok = mCameraListenServer->Listen(CameraServer_ListenPort);
	assert(ok);

	mTwist = (ButtonScriptDevice*)mTwistSource->CreateDevice();
	mTwist->mIniID = std::to_string(Twist_ID);
	refresh.AddDeviceRefreshable(this, SparkFun_UpdateFrequency, mTwistSource, mTwist);
	Exec::RegisterBang("twistClicked", Bang_TwistClicked); // TODO: remove this code, the bang has changed. we are now using the click for something else

	#ifdef USE_BUTTONS
	mRedButton = (ButtonScriptDevice*)mButtonSource->CreateDevice();
	mRedButton->mIniID = std::to_string(RedButton_ID);
	refresh.AddDeviceRefreshable(this, SparkFun_UpdateFrequency, mButtonSource, mRedButton);
	Exec::RegisterBang("redClicked", Bang_RedClicked); // bit weird: tie to event generated from yaml node
	SetState("buttons", RedButton_ID, "bri", "0.005"); // default was 100, aka 0.4

	mGreenButton = (ButtonScriptDevice*)mButtonSource->CreateDevice();
	mGreenButton->mIniID = std::to_string(GreenButton_ID);
	refresh.AddDeviceRefreshable(this, SparkFun_UpdateFrequency, mButtonSource, mGreenButton);
	Exec::RegisterBang("greenClicked", Bang_GreenClicked);
	#endif
}

void SparkFunModule::TickListener()
{
	#if 0
	static bool gEvent = false; // TODO: take from a listen server

	if (gEvent)
	{
		gEvent = false;

		CameraEvent();
	}
	#else
	mCameraListenServer->ManualTick();
	#endif
}

int SparkFunModule::Bang_TwistClicked(const char* args, Exec::TStringArray* outStrings)
{
	gThis->CameraEvent();

	return 0;
}

void SparkFunModule::CameraEvent()
{
	if (mRedButton->mFlag.Get() == false)
	{
		Exec::Run("!stack_setpage Camera", false);

		Exec::Run("!ss_unblanknow", false);

		// enable green (yeah these feel like they should go via our (derived) Source)
		SetState("buttons", GreenButton_ID, "flag", "1");
	}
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

//
// twist
//

void SparkFunModule::LoadMeterDefs()
{
	{
		MeterDef def;
		def.mLabel = "Play PC In";
		def.mSourceName = "alsa";
		def.mDeviceName = "Mic-Creative Technology Ltd Sound Blaster Play! 3 at usb-xhci-hcd.1-1, full speed-capture";
		mMeters.push_back(def);
	}

	{
		MeterDef def;
		def.mLabel = "MP3";
		def.mSourceName = "mpdvolume";
		def.mDeviceName = "MPD";
		mMeters.push_back(def);
	}

	Exec::RegisterBang("sparkfun_twistScroll", Bang_TwistScroll);
	Exec::RegisterBang("sparkfun_twistClick", Bang_TwistClick);
}

class MeterRefreshable : public Refreshable
{
public:
	MeterRefreshable(SparkFunModule::MeterDef& def)
		: mDef(def)
	{
	}

	// Refreshable
	virtual std::string Worker_DescribeRefreshable() const override { return "plap"; }
	virtual void RefreshStarted() override
	{
		mValid = false;
	}
	virtual void RefreshComplete(Device* sourceDevice, bool applyResults) override
	{
		const bool debug = false;

		// lazy assumption, ideally we'd use reflection to look up the property name instead
		BasicDevice* srcBasicDevice = (BasicDevice*)sourceDevice;
		BasicDevice* dstBasicDevice = mDef.mTargetDevice;

		#ifdef REFRESH_DEVICE
		if (sourceDevice && applyResults)
		{
			dstBasicDevice->RefreshFrom(*srcBasicDevice);
			//mValue = basicDevice->mValue.Get();
			mValid = true;

			if (debug)
				printf("%s: %.02f\n", dstBasicDevice->mIniID.c_str(), dstBasicDevice->mValue.Get());
		}
		else if (debug)
			printf("%s: INVALID\n", dstBasicDevice->mIniID.c_str());
		#endif
	}

private:
	SparkFunModule::MeterDef& mDef;
	//FloatPropertyData mValue;
	bool mValid = false;
};

void SparkFunModule::AddMeterRefreshables()
{
	for(MeterDef& def : mMeters)
	{
		// create target refreshable
		def.mRefreshable = new MeterRefreshable(def);

		// create an HNode with sufficient data for Source::CreateDeviceFromHNode()
		HNode hNode;
		hNode.AddKeyValue("id", def.mDeviceName.c_str());
		hNode.AddKeyValue("label", def.mLabel.c_str());
		#if 0 // fails because it isn't at the frequency of the source
		char freq[64];
		sprintf(freq, "%.02f", SparkFun_UpdateFrequency);
		hNode.AddKeyValue("frequency", freq);
		#endif

		// look up the source by name, ask it to create us a compatible Device which will be our holder.
		// during populate it will call the Refreshable's RefreshComplete, where we can populate data
		def.mTargetDevice = (BasicDevice*)CreateRefreshableDevice(def.mRefreshable, def.mSourceName, &hNode, RefreshHandler::Static_Get());
	}
}

std::string SparkFunModule::MeterDef::Format() const
{
	char lhs[256];
	sprintf(lhs, "%s:", mTargetDevice->mName.Get());

	char rhs[32];
	sprintf(rhs, "%.02f", mTargetDevice->mValue.Get());

	while(strlen(lhs) + strlen(rhs) < 20)
		strcat(lhs, " ");
	strcat(lhs, rhs);
	return std::string(lhs);
}

int SparkFunModule::Bang_TwistScroll(const char* args, Exec::TStringArray* outStrings)
{
	if (gThis)
		gThis->MeterScroll(args);

	return 0;
}

void SparkFunModule::MeterScroll(const char* args)
{
	//printf("args:%s\n", args);

	if (gThis->mSelectedMeter >= 0 && mSelectedMeter < mMeters.size())
	{
		MeterDef& meter = mMeters[gThis->mSelectedMeter];
		BasicDevice* basicDevice = (BasicDevice*)meter.mTargetDevice;

		float f = basicDevice->mValue.Get();
		float delta = atof(args);
		// TODO: values from correct step/min/max (eg. DeviceFactory::UI_GetSliderRanges())
		delta *= 0.1f;
		f += delta;
		f = std::min(f, 1.0f);
		f = std::max(f, 0.0f);
		basicDevice->mValue.Set(f);

		#ifdef REFRESH_DEVICE
		// see DeviceLayoutNode::ProcessEvent(UIControl* control)
		// better still: BasicDeviceUILayoutNode::UIEvent()
		DeviceFactory* handler = basicDevice->mOwner;
		DeviceMessage* message = new DeviceMessage(handler);
		message->mDevice = basicDevice;
		message->mChangedProperty = &basicDevice->mValue;
		// give ui a chance to modify it
		handler->UI_ChangedDeviceProperty(*message->mDevice, *message);
		// if it's still valid
		if (message->mChangedProperty != DeviceMessage::PropNone)
			handler->QueueWorkerMessage(message);
		else
			delete message;
		#endif

		//printf("setting %s to %.02f\n", basicDevice->mIniID.c_str(), f);
	}
}

int SparkFunModule::Bang_TwistClick(const char* args, Exec::TStringArray* outStrings)
{
	if (gThis)
		gThis->MeterClick();

	return 0;
}

void SparkFunModule::MeterClick()
{
	if (++mSelectedMeter >= mMeters.size())
		mSelectedMeter = 0;
}

void SparkFunModule::RemoveMeterSources()
{
	for(MeterDef& def : mMeters)
	{
		RefreshHandler::Static_Get().RemoveDeviceRefreshable(def.mRefreshable);
	}
}
