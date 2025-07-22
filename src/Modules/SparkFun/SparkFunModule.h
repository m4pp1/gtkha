#pragma once
#include "common.h"
#include "Modules/Module.h"
#include "Util/ChildProcess.h"
#include "Util/Exec.h" // Exec::TStringArray
#include "Util/Config/ConfigFile.h"

class SparkFunHelper;
class MediaModule;

struct SparkFunState
{
	std::string mTimeText;
	std::string mTempText;
	std::string mMPDText;
	std::string mDetail;
};

class SparkFunModule : public Module
{
public:
	SparkFunModule(const InitParams& initParams);
	virtual ~SparkFunModule();

	virtual void AddSources(const SecretsReader& secretsConfig, std::vector<Source*>& sources) override;
	virtual bool CreateUINode(const HNode* hNode, LayoutNode* parentLayoutNode, const LayoutNodeInitData& init, const bool bTest, UILayoutNode** outNode) override;

	virtual void Worker_Tick() override;
	virtual void Main_Tick() override;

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

	float mTemp = 0;

	static float gLum;
	static bool  gLumDirty;

	struct ScriptDef
	{
		std::string mScriptPath; // path to script to run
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

			ConfigFileSection section;
			section.m_keys.push_back(scriptKeyValue);
			section.m_keys.push_back(aliasKeyValue);

			return section;
		}
	};
	std::vector<ScriptDef> mDefs;

	static UILayoutNode* Static_GenericNodeFactoryFunc(const ScriptDef& def, const HNode* hNode, LayoutNode* parentLayoutNode, const LayoutNodeInitData& init);
};
