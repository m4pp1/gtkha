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
struct ButtonScriptDevice;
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

	// exposed for SparkFunCameraListenServer
	void CameraEvent();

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

	// buttons
	SparkFunCameraListenServer* mCameraListenServer = nullptr;
	Source* mButtonSource = nullptr;
	ButtonScriptDevice* mRedButton = nullptr;
	ButtonScriptDevice* mGreenButton = nullptr;
	Source* mTwistSource = nullptr;
	ButtonScriptDevice* mTwist = nullptr;
	void RegisterButtons(RefreshHandler& refresh);
	void TickListener();
	static int Bang_TwistClicked(const char* args, Exec::TStringArray* outStrings);
	static int Bang_RedClicked(const char* args, Exec::TStringArray* outStrings);
	static int Bang_GreenClicked(const char* args, Exec::TStringArray* outStrings);

	// lcd
	Source* mTempSource = nullptr;
	ButtonScriptDevice* mTempDevice = nullptr;

	Source* mLCDSource = nullptr;
	ButtonScriptDevice* mLCDDevice = nullptr;
	static bool gWritingLum;

	// twist
	void LoadMeterDefs();
	void AddMeterRefreshables();
	void RemoveMeterSources();
	static int Bang_TwistScroll(const char* args, Exec::TStringArray* outStrings);
	static int Bang_TwistClick(const char* args, Exec::TStringArray* outStrings);
	void MeterScroll(const char* args);
	void MeterClick();
	friend class MeterRefreshable;
	struct MeterDef
	{
		// public
		std::string mLabel;
		std::string mSourceName;
		std::string mDeviceName;
		std::string mPropertyName = "value"; // BasicDevice::mValue

		std::string Format() const;

		// private
		Refreshable* mRefreshable;
		BasicDevice* mTargetDevice;
	};
	std::vector<MeterDef> mMeters;
	int mSelectedMeter = 0;
};
