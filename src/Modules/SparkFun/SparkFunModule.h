#pragma once
#include "common.h"
#include "Modules/Module.h"
#include "Device/Refreshable.h"
#include "Util/Exec.h" // Exec::TStringArray
#include "Util/Config/ConfigFile.h"
#include <mutex>

class  MediaModule;
struct BasicDevice;
struct Device;
class  SparkFunScriptSource;
struct SparkFunScriptDevice;
struct LCDEventSparkFunScriptDevice;
class  SparkFunCameraListenServer;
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
	#if 0		
	virtual bool CreateUINode(const HNode* hNode, LayoutNode* parentLayoutNode, const LayoutNodeInitData& init, const bool bTest, UILayoutNode** outNode) override;
	#endif

	virtual void InitMainWindow(const InitMainWindowState& initMainWindowState) override;
	virtual void DestroyMainWindow() override;

	virtual void Main_Tick() override;

	// Refreshable
	virtual std::string Worker_DescribeRefreshable() const override { return "SparkFunModule"; }
	virtual void RefreshStarted() override;
	virtual void RefreshComplete(Device* sourceDevice, bool applyResults) override;

	// our module tick is quite considerable (at time of writing the SerLCD output is slow),
	// so we want run roughly once a second, but not blocking the main 1.0 refresh
	static constexpr float SparkFun_UpdateFrequency = 0.1f;

	// exposed for SparkFunSources
	static const char* gPythonScriptPath;
	static std::mutex& Static_GetClientMutex();
	SparkFunState& GetMutableState() { return mState; }
	static bool SetState(const char* type, const int ID, const char* param, const char* value); // TODO: Static_

protected:
	friend class SparkFunHelper;
	static void Helper_ThreadCallback(const SparkFunState& state);
	
private:
	#if 0
	void UpdateStateTemp(Device* sourceDevice);
	#endif

	static int Bang_GetLum(const char* args, Exec::TStringArray* outStrings);
	static int Bang_SetLum(const char* args, Exec::TStringArray* outStrings);

private:
	bool mLCDIsLarge = false;
	int mLCDWidth;
	int mLCDHeight;

	ChildProcess* mServer;
	TransientConfig& mTransientConfig;
	MediaModule* mMedia;

	static SparkFunModule* gThis;

	SparkFunState mState;

	struct ScriptDef
	{
		std::string mScriptPath; // path to script to run
		std::string mSuffix;     // suffix string to pass to script
		std::string mName;       // 'alias' value for Source and type name for UILayoutNode
		#if 0
		UILayoutNode* (*mNodeFactoryFunc)(const ScriptDef& def, const HNode* hNode, LayoutNode* parentLayoutNode, const LayoutNodeInitData& init);
		#endif

		ConfigFileSection CreateSection()
		{
			ConfigFileKeyValue scriptKeyValue;
			scriptKeyValue.m_key = "script";
			scriptKeyValue.m_value = mScriptPath;

			// i don't think we need to set this
			ConfigFileKeyValue aliasKeyValue;
			aliasKeyValue.m_key = "alias";
			aliasKeyValue.m_value = mName;

			ConfigFileKeyValue suffixKeyValue;
			suffixKeyValue.m_key = "suffix";
			suffixKeyValue.m_value = mSuffix;

			ConfigFileSection section;
			section.m_keys.push_back(scriptKeyValue);
			section.m_keys.push_back(aliasKeyValue);
			section.m_keys.push_back(suffixKeyValue);

			return section;
		}
	};
	std::vector<ScriptDef> mDefs;

	#if 0
	static UILayoutNode* Static_GenericNodeFactoryFunc(const ScriptDef& def, const HNode* hNode, LayoutNode* parentLayoutNode, const LayoutNodeInitData& init);
	#endif

	// dynamic
	#if 0
	struct LoadedDevice
	{
		std::string mSourceName;
		std::string mDeviceName;

		std::string mInitCmd;
		std::string mClickCmd;
		std::string mTwistCmd;

		SparkFunScriptDevice* mDevice = nullptr;
	};
	std::vector<LoadedDevice> mLoadedDevices;
	#else
	std::vector<const ConfigFileSection*> mDeviceSections;
	std::vector<SparkFunScriptDevice*> mDevices;
	#endif
	void LoadDevices(const std::vector<ConfigFileSection>& sections);
	void RegisterDevices(RefreshHandler& refresh);
	void UpdateDevice(Device* sourceDevice);

	static int Bang_Set(const char* args, Exec::TStringArray* outStrings);
	static int Bang_Get(const char* args, Exec::TStringArray* outStrings);
	static int Bang_FlippedGet(const char* args, Exec::TStringArray* outStrings);
	static int Bang_Toggle(const char* args, Exec::TStringArray* outStrings);
	int Get(const char* args, Exec::TStringArray* outStrings, bool flip);

	#if 0
	// buttons
	SparkFunScriptSource* mButtonSource = nullptr;
	SparkFunScriptSource* mTwistSource = nullptr;

	// temp
	SparkFunScriptSource* mTempSource = nullptr;

	// lcd
	SparkFunScriptSource* mLCDSource = nullptr;
	SparkFunScriptDevice* mLCDDevice = nullptr;
	#else
	std::vector<SparkFunScriptSource*> mSources;
	LCDEventSparkFunScriptDevice* mLCDDevice = nullptr;
	#endif
};
