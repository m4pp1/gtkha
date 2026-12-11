#pragma once
#include "common.h"
#include "Modules/Module.h"
#include "Refresh/Refreshable.h"
#include "Util/Exec.h" // Exec::TStringArray
#include "Util/Config/ConfigFile.h"
#include <mutex>

class  MediaModule;
struct Device;
class  SparkFunScriptSource;
struct SparkFunScriptDevice;
struct LCDEventSparkFunScriptDevice;
class  ChildProcess;

struct SparkFunState
{
	std::string mTimeText;
	std::string mTempText;
	std::string mMPDText;
	std::string mDetail;
	std::string mTwistText;
};

class SparkFunModule : public Module, public Refreshable
{
public:
	SparkFunModule(const InitParams& initParams);
	virtual ~SparkFunModule();

	// Module
	virtual void AddSources(const SecretsReader& secretsConfig, std::vector<Source*>& sources) override;

	virtual void InitMainWindow(const InitMainWindowState& initMainWindowState) override;
	virtual void DestroyMainWindow() override;

	virtual void Main_Tick(float dt) override;

	// Refreshable
	virtual std::string Worker_DescribeRefreshable() const override { return "SparkFunModule"; }
	virtual void RefreshStarted() override;
	virtual void RefreshComplete(Device* sourceDevice, bool applyResults) override;

	// our module tick is quite considerable (at time of writing the SerLCD output is slow),
	// so we want run roughly once a second, but not blocking the main 1.0 refresh
	static constexpr float SparkFun_UpdateFrequency = 0.1f;

	// exposed for SparkFunSources
	static const char* gPythonScriptPath;
	static std::recursive_mutex& Static_GetClientMutex();
	SparkFunState& GetMutableState() { return mState; }
	static bool SetState(const char* type, const int ID, const char* param, const char* value); // TODO: Static_

protected:
	friend class SparkFunHelper;
	static void Helper_ThreadCallback(const SparkFunState& state);
	
private:
	ChildProcess* mServer;
	TransientConfig& mTransientConfig;
	MediaModule* mMedia;

	static SparkFunModule* gThis;

	SparkFunState mState;

	// Source setup
	struct ScriptDef
	{
		std::string mScriptPath; // path to script to run
		std::string mName;       // see below

		ConfigFileSection CreateSection()
		{
			ConfigFileKeyValue scriptKeyValue;
			scriptKeyValue.m_key = "script";
			scriptKeyValue.m_value = mScriptPath;

			// Source will return this from GetName()
			ConfigFileKeyValue aliasKeyValue;
			aliasKeyValue.m_key = "alias";
			aliasKeyValue.m_value = mName;

			// suffix string to pass to script
			ConfigFileKeyValue suffixKeyValue;
			suffixKeyValue.m_key = "suffix";
			suffixKeyValue.m_value = mName;

			ConfigFileSection section;
			section.m_keys.push_back(scriptKeyValue);
			section.m_keys.push_back(aliasKeyValue);
			section.m_keys.push_back(suffixKeyValue);

			return section;
		}
	};
	std::vector<ScriptDef> mDefs;

	// data required during loading
	std::vector<const ConfigFileSection*> mDeviceSections;

	// dynamic
	std::vector<SparkFunScriptSource*> mSources;
	std::vector<SparkFunScriptDevice*> mDevices;
	LCDEventSparkFunScriptDevice* mLCDDevice = nullptr;

	static int Bang_GetLCDLum(const char* args, Exec::TStringArray* outStrings);
	static int Bang_SetLCDLum(const char* args, Exec::TStringArray* outStrings);

	static int Bang_GetLCDEnabled(const char* args, Exec::TStringArray* outStrings);
	static int Bang_SetLCDEnabled(const char* args, Exec::TStringArray* outStrings);

	static int Bang_Set(const char* args, Exec::TStringArray* outStrings);
	static int Bang_GetBool(const char* args, Exec::TStringArray* outStrings);
	static int Bang_FlippedGetBool(const char* args, Exec::TStringArray* outStrings);
	static int Bang_ToggleBool(const char* args, Exec::TStringArray* outStrings);
	int GetBool(const char* args, Exec::TStringArray* outStrings, bool flip);
};
