#pragma once
#include "common.h"
#include "Modules/Module.h"
#include "Device/Refreshable.h"
#include "Util/ChildProcess.h"
#include "Util/Exec.h" // Exec::TStringArray
#include "Util/Config/ConfigFile.h"
#include <mutex>

class  MediaModule;
struct BasicDevice;
struct Device;
struct SparkFunScriptDevice;
class  SparkFunCameraListenServer;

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
	virtual bool CreateUINode(const HNode* hNode, LayoutNode* parentLayoutNode, const LayoutNodeInitData& init, const bool bTest, UILayoutNode** outNode) override;

	virtual void InitMainWindow(const InitMainWindowState& initMainWindowState) override;
	virtual void DestroyMainWindow() override;

	virtual void Worker_Tick() override;
	virtual void Main_Tick() override;

	// Refreshable
	virtual std::string Worker_DescribeRefreshable() const override { return "SparkFunModule"; }
	virtual void RefreshStarted() override;
	virtual void RefreshComplete(Device* sourceDevice, bool applyResults) override;

	// our module tick is quite considerable (at time of writing the SerLCD output is slow),
	// so we want run roughly once a second, but not blocking the main 1.0 refresh
	static constexpr float SparkFun_UpdateFrequency = 0.1f;

	static const char* gPythonScriptPath;
	static std::mutex& Static_GetClientMutex();

	#if 0
	// exposed for SparkFunCameraListenServer
	void CameraEvent();
	#endif

protected:
	friend class SparkFunHelper;
	static void Helper_ThreadCallback(const SparkFunState& state);
	
private:
	static int Bang_GetLum(const char* args, Exec::TStringArray* outStrings);
	static int Bang_SetLum(const char* args, Exec::TStringArray* outStrings);

private:
	ChildProcess mServer;
	TransientConfig& mTransientConfig;
	MediaModule* mMedia;

	static SparkFunModule* gThis;

	SparkFunState mState;

	struct ScriptDef
	{
		std::string mScriptPath; // path to script to run
		std::string mSuffix;     // suffix string to pass to script
		std::string mName;       // 'alias' value for Source and type name for UILayoutNode
		UILayoutNode* (*mNodeFactoryFunc)(const ScriptDef& def, const HNode* hNode, LayoutNode* parentLayoutNode, const LayoutNodeInitData& init);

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

	static UILayoutNode* Static_GenericNodeFactoryFunc(const ScriptDef& def, const HNode* hNode, LayoutNode* parentLayoutNode, const LayoutNodeInitData& init);

	// dynamic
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
	void LoadDevices(const std::vector<ConfigFileSection>& sections);
	void UpdateDevice(Device* sourceDevice);

	static int Bang_Set(const char* args, Exec::TStringArray* outStrings);
	static int Bang_Get(const char* args, Exec::TStringArray* outStrings);
	static int Bang_FlippedGet(const char* args, Exec::TStringArray* outStrings);
	static int Bang_Toggle(const char* args, Exec::TStringArray* outStrings);
	int Get(const char* args, Exec::TStringArray* outStrings, bool flip);

	// buttons
	Source* mButtonSource = nullptr;
	#if 0
	SparkFunScriptDevice* mRedButton = nullptr;
	SparkFunScriptDevice* mGreenButton = nullptr;
	#endif
	Source* mTwistSource = nullptr;
	#if 0
	SparkFunScriptDevice* mTwist = nullptr;
	#endif
	void RegisterButtons(RefreshHandler& refresh);
	#if 0
	static int Bang_IsCameraSwitchEnabled(const char* args, Exec::TStringArray* outStrings);
	static int Bang_CameraEvent(const char* args, Exec::TStringArray* outStrings);
	static int Bang_RedClicked(const char* args, Exec::TStringArray* outStrings);
	static int Bang_GreenClicked(const char* args, Exec::TStringArray* outStrings);
	#endif

	// lcd
	Source* mTempSource = nullptr;
	SparkFunScriptDevice* mTempDevice = nullptr;

	Source* mLCDSource = nullptr;
	SparkFunScriptDevice* mLCDDevice = nullptr;
};
