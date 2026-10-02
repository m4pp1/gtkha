// hopefully we can abstract some of the python venv stuff into here
// rather than having to hardcode paths into the shebang of the .py files

#include "Modules/SparkFun/SparkFunModule.h"
#include "Modules/SparkFun/Derived/ButtonEventSparkFun.h"
#include "Modules/SparkFun/Derived/TwistEventSparkFun.h"
#include "Modules/SparkFun/Derived/TempSparkFun.h"
#include "Modules/SparkFun/Derived/LCDSparkFun.h"
#include "Refresh/Refresh.h"
#include "Util/ChildProcess.h"
#include "Util/Profile.h"
#include <time.h>
#include <unistd.h>
#include <thread>

REGISTER_MODULE_FACTORY(SparkFun, SparkFunModule, SparkFunModule);

SparkFunModule* SparkFunModule::gThis = nullptr;

// by exposing this, we can detect it and shortcut it
const char* SparkFunModule::gPythonScriptPath = "./scripts/sparkfun/client.py";

// LCDSparkFun.h doesn't have a cpp, so these end up here
bool LCDEventSparkFunScriptSource::gLCDIsLarge;
int  LCDEventSparkFunScriptSource::gLCDWidth;
int  LCDEventSparkFunScriptSource::gLCDHeight;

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
		std::lock_guard<std::recursive_mutex> lock(mClientMutex);

		return Exec::Run(cmd, mute, outStrings);
	}

	std::recursive_mutex& GetClientMutex()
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
				std::lock_guard<std::recursive_mutex> lock(mClientMutex);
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
	std::recursive_mutex mClientMutex;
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
	LCDEventSparkFunScriptSource::Static_LoadConfig(initParams.mModuleConfig);

	// TODO: some way of indicating the child task should be killed with the parent task
	// atexit() wasn't triggered when we are killed from the debugger
	static const char* killCmd = "killall server.py"; // not ideal being unpathed

	std::vector<const char*> childArgs;
	childArgs.push_back("./scripts/sparkfun/server.py");
	LCDEventSparkFunScriptSource::Static_AppendServerCmdline(childArgs);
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
	Exec::RegisterBang("sf_set", Bang_Set);
	Exec::RegisterBang("sf_toggle_bool", Bang_ToggleBool);
	Exec::RegisterBang("sf_get_bool", Bang_GetBool);
	Exec::RegisterBang("sf_flipped_get_bool", Bang_FlippedGetBool);

	Exec::RegisterBang("sparkfun_getlcdlum", Bang_GetLCDLum);
	Exec::RegisterBang("sparkfun_setlcdlum", Bang_SetLCDLum);

	Exec::RegisterBang("sparkfun_getlcdenabled", Bang_GetLCDEnabled);
	Exec::RegisterBang("sparkfun_setlcdenabled", Bang_SetLCDEnabled);

	// gather device sections
	for(const ConfigFileSection& section : initParams.mModuleReader.GetSections())
		if (section.m_name == "SparkFun.Device")
			mDeviceSections.push_back(&section);	
}

SparkFunModule::~SparkFunModule()
{
	// gHelper deleted elsewhere

	delete mServer;

	gThis = nullptr;
}

void SparkFunModule::AddSources(const SecretsReader& secretsConfig, std::vector<Source*>& sources)
{
	// - potentially we could decide at least which of these modules to load based on data in modules.ini.
	// - at some point i'd hoped the code would be generic enough that we wouldn't require per-source logic, 
	//   but the size of the logic for each source/device shows that isn't possible

	mSources.clear();

	{
		ScriptDef def;
		def.mScriptPath = gPythonScriptPath;
		def.mName = ButtonEventSparkFunScriptDevice::Static_SourceName;
		mDefs.push_back(def);

		mSources.push_back(ScriptSource::Create<ButtonEventSparkFunScriptSource>(secretsConfig, def.CreateSection()));
	}

	{
		ScriptDef def;
		def.mScriptPath = gPythonScriptPath;
		def.mName = TwistEventSparkFunScriptDevice::Static_SourceName;
		mDefs.push_back(def);		

		mSources.push_back(ScriptSource::Create<TwistEventSparkFunScriptSource>(secretsConfig, def.CreateSection()));
	}

	{
		ScriptDef def;
		def.mScriptPath = gPythonScriptPath;
		def.mName = TempEventSparkFunScriptDevice::Static_SourceName;
		mDefs.push_back(def);		

		mSources.push_back(ScriptSource::Create<TempEventSparkFunScriptSource>(secretsConfig, def.CreateSection()));
	}

	{
		ScriptDef def;
		def.mScriptPath = gPythonScriptPath;
		def.mName = LCDEventSparkFunScriptDevice::Static_SourceName;
		mDefs.push_back(def);		

		mSources.push_back(ScriptSource::Create<LCDEventSparkFunScriptSource>(secretsConfig, def.CreateSection()));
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

	assert(!mDevices.size() && !mLCDDevice);

	for(const ConfigFileSection* section : mDeviceSections)
	{
		const char* sourceName = section->GetMandatoryValue("source");
		const char* deviceName = section->GetMandatoryValue("device");

		SparkFunScriptSource* source = nullptr;
		for(SparkFunScriptSource* iterSource : mSources)
			if (!strcmp(iterSource->GetName(), sourceName))
				source = iterSource;
		assertm(source, "%s: source name not found in mSources[]", sourceName);

		SparkFunScriptDevice* device = (SparkFunScriptDevice*)source->CreateDevice();
		source->InitDeviceFromINI(device, *section);
		refresh.AddDeviceRefreshable(this, SparkFun_UpdateFrequency, source, device);

		mDevices.push_back(device);
		if (!strcmp(sourceName, LCDEventSparkFunScriptDevice::Static_SourceName))
			mLCDDevice = (LCDEventSparkFunScriptDevice*)device;
	}

	for(SparkFunScriptDevice* device : mDevices)
		if (device->mInitCmd.size())
			Exec::Run(device->mInitCmd.c_str(), true);
}

void SparkFunModule::DestroyMainWindow()
{
	RefreshHandler::Static_RemoveRefreshable(this);

	// cleanup early, due to flow
	// - GtkWindowDestroyed called as UI shuts down, this calls *Module::DestroyMainWindow()
	// - as we leave the scope of the main source file, we call FreeSources()
	// - *Module dtors are called
	// unless we delete the (devices and) helper early, the helper's callback will fire and deref the deleted Source.
	// if we later still need the helper for shutdown, consider the above issue when refactoring

	// remove devices
	{
		std::lock_guard<std::recursive_mutex> lock(gHelper->GetClientMutex());
		for(Device* device : mDevices)
			delete device;
		mDevices.clear();
		mLCDDevice = nullptr;
	}

	// delete helper
	assert(gHelper);
	delete gHelper;
	gHelper = nullptr;
}

std::recursive_mutex& SparkFunModule::Static_GetClientMutex()
{
	return gHelper->GetClientMutex();
}

//
// refresh
//

void SparkFunModule::RefreshStarted()
{
}

void SparkFunModule::RefreshComplete(Device* sourceDevice, bool applyResults)
{
	if (sourceDevice == nullptr)
	{
		// when we AddDeviceRefreshable() we specify a Device* so we can uniquely identify them here.
		// when called with null, it implies Refresh::Tick() knows it needs to call the callback, 
		// but the filter lookup failed. Also added logging there.
		printf("SparkFunModule::RefreshComplete() called with null sourceDevice (likely cause: filter lookup failed)\n");
	}
	else if (!applyResults)
	{
		// imperfect, but avoids some errors
	}
	else
	{
		for(SparkFunScriptDevice* device : mDevices)
		{
			if (device->IDMatches(sourceDevice))
			{
				// copy properties from refresh
				device->RefreshFrom(*sourceDevice);

				// now our local devices properties have been 'refresh'ed
				// we can process the data we got, eg. to respond to 'events' or update 'state' for subsequent lcd output
				SparkFunScriptSource* source = (SparkFunScriptSource*)device->mOwner;
				source->RefreshDevice(device);
			}
		}
	}
}

//
// lcd: text
//

void SparkFunModule::Main_Tick()
{
	if (mLCDDevice)
	{
		LCDEventSparkFunScriptSource* source = (LCDEventSparkFunScriptSource*)mLCDDevice->mOwner;
		source->Main_PopulateState(mState, mMedia);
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
			source->Helper_Format(gThis->mState, output);

			std::string quotedOutput = std::string("\"") + output + std::string("\"");
			SetState(device->mOwner->GetName(), device->GetSparkFunID(), "text", quotedOutput.c_str());
		}
	}
}

//
// lcd: lum
//

// called from MessageWorker (MessageWorker::ServiceQueue -> RefreshHandler:::Worker_HandleMessage -> Sliders::Worker_HandleMessage)
int SparkFunModule::Bang_GetLCDLum(const char* args, Exec::TStringArray* outStrings)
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
int SparkFunModule::Bang_SetLCDLum(const char* args, Exec::TStringArray* outStrings)
{
	// update cached value
	if (gThis)
	{
		if (LCDEventSparkFunScriptDevice* device = gThis->mLCDDevice)
		{
			float value = atof(args);
			device->mValue.Set(value);

			// should Script have something like 'send event'? or maybe we bind our property somehow?
			bool ret = SetState(device->mOwner->GetName(), device->GetSparkFunID(), "value", args);
			return ret;
		}
	}

	return 0;
}

// see comments in SparkFunModule::Bang_GetLCDLum()
int SparkFunModule::Bang_GetLCDEnabled(const char* args, Exec::TStringArray* outStrings)
{
	bool flag = 0;
	if (gThis && gThis->mLCDDevice)
		flag = gThis->mLCDDevice->mFlag.Get();

	return flag ? 0 : 1;
}

// see comments in SparkFunModule::Bang_SetLCDLum()
int SparkFunModule::Bang_SetLCDEnabled(const char* args, Exec::TStringArray* outStrings)
{
	if (gThis)
	{
		if (LCDEventSparkFunScriptDevice* device = gThis->mLCDDevice)
		{
			bool value = atoi(args);
			device->mFlag.Set(value);

			bool ret = SetState(device->mOwner->GetName(), device->GetSparkFunID(), "flag", args);
			return ret;
		}
	}

	return 0;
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

// since we're returning a value, rather than setting something in outStrings
// i'm explicitly marking all these method names with 'bool'
int SparkFunModule::GetBool(const char* args, Exec::TStringArray* outStrings, bool flip)
{
	std::string tmpArgs(args);
	char* cArgs = const_cast<char*>(tmpArgs.c_str());

	const char* delimit = " ";
	const char* deviceType = strtok(cArgs, delimit);
	const char* deviceID = strtok(nullptr, delimit);
	const char* param = strtok(nullptr, delimit);

	for(SparkFunScriptDevice* device : mDevices)
	{
		DeviceFactory* source = device->mOwner;

		if (!strcmp(source->GetName(), deviceType) && device->mIniID == deviceID)
		{
			const Reflectable::TypeInfo& data = device->GetTypeInfo();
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

int SparkFunModule::Bang_GetBool(const char* args, Exec::TStringArray* outStrings)
{
	return gThis->GetBool(args, outStrings, false);
}

int SparkFunModule::Bang_FlippedGetBool(const char* args, Exec::TStringArray* outStrings)
{
	return gThis->GetBool(args, outStrings, true);
}

int SparkFunModule::Bang_ToggleBool(const char* args, Exec::TStringArray* outStrings)
{
	int ret = gThis->GetBool(args, outStrings, false);

	std::string newArgs(args);
	newArgs += " ";
	newArgs += std::to_string(ret); // we'd expect to flip this, but because it's an exit code we pass it through as is

	return Bang_Set(newArgs.c_str(), nullptr);
}
