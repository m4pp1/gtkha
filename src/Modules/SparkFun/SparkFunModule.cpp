// hopefully we can abstract some of the python venv stuff into here
// rather than having to hardcode paths into the shebang of the .py files

#include "Modules/SparkFun/SparkFunModule.h"
#include "Modules/SparkFun/Derived/ButtonEventSparkFun.h"
#include "Modules/SparkFun/Derived/TwistEventSparkFun.h"
#include "Modules/SparkFun/Derived/TempSparkFun.h"
#include "Modules/SparkFun/Derived/LCDSparkFun.h"
#include "Device/Refresh.h"
#include "Loader/Main.h"
#include "Util/ChildProcess.h"
#include "Util/Profile.h"
#include <time.h>
#include <unistd.h>
#include <thread>

REGISTER_MODULE_FACTORY(SparkFun, SparkFunModule, SparkFunModule);

SparkFunModule* SparkFunModule::gThis = nullptr;

// by exposing this, we can detect it and shortcut it
const char* SparkFunModule::gPythonScriptPath = "./scripts/sparkfun/client.py";

//
// SparkFunHelper
//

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

bool SparkFunModule::SetState(const char* type, const int ID, const char* param, const char* value)
{
	char cmd[512];
	sprintf(cmd, "%s set %s %d %s %s", SparkFunModule::gPythonScriptPath, type, ID, param, value);
	return gHelper->ClientExec(cmd, true, nullptr);
}

//
// SparkFunModule
//

SparkFunModule::SparkFunModule(const InitParams& initParams)
	: Module(initParams)
	, mTransientConfig(initParams.mTransientConfig)
{
	// small display is 16x2
	// large display is 20x4
	initParams.mModuleConfig.GetMandatoryBool("largelcd", mLCDIsLarge);
	mLCDWidth  = mLCDIsLarge ? 20 : 16;
	mLCDHeight = mLCDIsLarge ? 4 : 2;

	// TODO: some way of indicating the child task should be killed with the parent task
	// atexit() wasn't triggered when we are killed from the debugger
	static const char* killCmd = "killall server.py"; // not ideal being unpathed

	std::vector<const char*> childArgs;
	char sw[32], sh[32];
	sprintf(sw, "%d", mLCDWidth);
	sprintf(sh, "%d", mLCDHeight);

	childArgs.push_back("./scripts/sparkfun/server.py");
	// ideally this could be done in LCDEventSparkFunScriptSource
	childArgs.push_back("-w");
	childArgs.push_back(sw);
	childArgs.push_back("-h");
	childArgs.push_back(sh);
	childArgs.push_back(nullptr);

	mServer = new ChildProcess(childArgs.data(), killCmd);

	RegisterForTick(initParams.mRefreshHandler, SparkFun_UpdateFrequency);

	gThis = this;
	mMedia = ModuleRegistry::Static_Find<MediaModule>();

	printf("SparkFun: waiting for server\n");
	sleep(1);
	if (!mServer->IsRunning())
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

	// TODO: inline the code here
	LoadDevices(initParams.mModuleReader.GetSections());
}

SparkFunModule::~SparkFunModule()
{
	assert(gHelper);
	delete gHelper;
	gHelper = nullptr;

	delete mServer;

	gThis = nullptr;
}

void SparkFunModule::AddSources(const SecretsReader& secretsConfig, std::vector<Source*>& sources)
{
	// possibly we could load this from modules.ini files, but we lose the ability to specify node factory and derived ScriptSource.
	// it's also possible we could replace ScriptSource with another loader which creates the reflected struct dynamically (still deriving Device).
	// below is a reasonable start though

	mSources.clear();

	{
		ScriptDef def;
		def.mScriptPath = gPythonScriptPath;
		def.mName = ButtonEventSparkFunScriptDevice::Static_SourceName;
		def.mSuffix = "buttons";
		mDefs.push_back(def);

		mSources.push_back(/*mButtonSource = */ScriptSource::Create<ButtonEventSparkFunScriptSource>(secretsConfig, def.CreateSection()));
	}

	{
		ScriptDef def;
		def.mScriptPath = gPythonScriptPath;
		def.mName = TwistEventSparkFunScriptDevice::Static_SourceName;
		def.mSuffix = "twists";
		mDefs.push_back(def);		

		mSources.push_back(/*mTwistSource = */ScriptSource::Create<TwistEventSparkFunScriptSource>(secretsConfig, def.CreateSection()));
	}

	{
		ScriptDef def;
		def.mScriptPath = gPythonScriptPath;
		def.mName = TempEventSparkFunScriptDevice::Static_SourceName;
		def.mSuffix = "temps";
		mDefs.push_back(def);		

		mSources.push_back(/*mTempSource = */ScriptSource::Create<TempEventSparkFunScriptSource>(secretsConfig, def.CreateSection()));
	}

	{
		ScriptDef def;
		def.mScriptPath = gPythonScriptPath;
		def.mName = LCDEventSparkFunScriptDevice::Static_SourceName;
		def.mSuffix = "lcds";
		mDefs.push_back(def);		

		mSources.push_back(/*mLCDSource = */ScriptSource::Create<LCDEventSparkFunScriptSource>(secretsConfig, def.CreateSection()));
	}

	for(SparkFunScriptSource* sfSource : mSources)
	{
		sfSource->SetModule(this);
		sources.push_back(sfSource);
	}
}

void SparkFunModule::InitMainWindow(const InitMainWindowState& initMainWindowState)
{
	RefreshHandler& refresh = RefreshHandler::Static_Get();

	// TODO: inline the code here
	RegisterDevices(refresh);
}

void SparkFunModule::DestroyMainWindow()
{
	RefreshHandler::Static_RemoveRefreshable(this);
}

std::mutex& SparkFunModule::Static_GetClientMutex()
{
	return gHelper->GetClientMutex();
}

//
//
//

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
	else
		UpdateDevice(sourceDevice);
}

//
// lcd: text
//

void SparkFunModule::Main_Tick()
{
	if (mLCDDevice)
	{
		LCDEventSparkFunScriptSource* source = (LCDEventSparkFunScriptSource*)mLCDDevice->mOwner;
		source->Main_PopulateState(mState, mMedia, mLCDIsLarge, mLCDWidth);
	}

	gHelper->SetState(mState);
}

void SparkFunModule::Helper_ThreadCallback(const SparkFunState& state)
{
	if (gThis)
	{
		if (LCDEventSparkFunScriptDevice* device = gThis->mLCDDevice)
		{
			LCDEventSparkFunScriptSource* source = (LCDEventSparkFunScriptSource*)device->mOwner;
			std::string output;
			source->Helper_Format(gThis->mState, output, gThis->mLCDIsLarge, gThis->mLCDWidth);

			// can we reuse SetState() for this?
			char cmdBuffer[256];
			sprintf(cmdBuffer, "%s set lcds %d text \"%s\"", 
				gPythonScriptPath,
				device->GetSparkFunID(),
				output.c_str());
			system(cmdBuffer);
		}
	}
}

//
// lcd: lum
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

// *generally* called from MessageWorker (MessageWorker::ServiceQueue -> RefreshHandler:::Worker_HandleMessage -> Sliders::Worker_UpdateState)
// there also a call on startup
int SparkFunModule::Bang_SetLum(const char* args, Exec::TStringArray* outStrings)
{
	// update cached value
	if (gThis && gThis->mLCDDevice)
	{
		float value = atof(args);
		gThis->mLCDDevice->mValue.Set(value);

		int id = gThis->mLCDDevice->GetSparkFunID();
		// should Script have something like 'send event'? or maybe we bind our property somehow?
		bool ret = SetState("lcds", id, "value", args);
		return ret;
	}

	return 0;
}

//
// buttons
//

void SparkFunModule::LoadDevices(const std::vector<ConfigFileSection>& sections)
{
	for(const ConfigFileSection& section : sections)
		if (section.m_name == "SparkFun.Device")
			mDeviceSections.push_back(&section);
}

void SparkFunModule::RegisterDevices(RefreshHandler& refresh)
{
	assert(!mDevices.size() && !mLCDDevice);

	for(const ConfigFileSection* section : mDeviceSections)
	{
		const char* sourceName = section->GetMandatoryValue("source");
		const char* deviceName = section->GetMandatoryValue("device");

		SparkFunScriptSource* source = nullptr;
		for(SparkFunScriptSource* iterSource : mSources)
			if (!strcmp(iterSource->GetName(), sourceName))
				source = iterSource;
		assert(source);

		SparkFunScriptDevice* device = (SparkFunScriptDevice*)source->CreateDevice();
		source->InitDeviceFromINI(device, *section);
		refresh.AddDeviceRefreshable(this, SparkFun_UpdateFrequency, source, device);

		mDevices.push_back(device);

		if (!strcmp(sourceName, LCDEventSparkFunScriptDevice::Static_SourceName))
			mLCDDevice = (LCDEventSparkFunScriptDevice*)device;
	}

	Exec::RegisterBang("sf_set", Bang_Set);
	Exec::RegisterBang("sf_toggle", Bang_Toggle);
	Exec::RegisterBang("sf_get", Bang_Get);
	Exec::RegisterBang("sf_flipped_get", Bang_FlippedGet);

	for(SparkFunScriptDevice* device : mDevices)
		if (device->mInitCmd.size())
			Exec::Run(device->mInitCmd.c_str(), true);
}

void SparkFunModule::UpdateDevice(Device* sourceDevice)
{
	for(SparkFunScriptDevice* device : mDevices)
	{
		if (device->IDMatches(sourceDevice))
		{
			// copy properties from refresh
			device->RefreshFrom(*sourceDevice);

			// do 'other stuff' now properties are updated
			SparkFunScriptSource* source = (SparkFunScriptSource*)device->mOwner;
			source->RefreshDevice(device);
		}
	}
}

//
// property access
//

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

	for(SparkFunScriptDevice* device : mDevices)
	{
		if (device->mIniID == deviceID)
		{
			const Reflectable::Data& data = device->GetReflectionData();
			const PropertyDef* def = data.Find(param);
			assert(def);
			if (def->mType == PropertyType::Bool)
			{
				const PropertyData* data = device->GetPropDataFor(*def);
				BoolPropertyData* boolData = (BoolPropertyData*)data;
				bool state = boolData->Get();
				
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
