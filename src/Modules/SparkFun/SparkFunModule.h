#pragma once
#include "common.h"
#include "Modules/Module.h"
#include "Util/ChildProcess.h"
#include "Util/Exec.h" // Exec::TStringArray

class SparkFunHelper;
class MediaModule;

struct SparkFunState
{
	std::string mTimeText;
	std::string mMPDText;
	std::string mDetail;
};

class SparkFunModule : public Module
{
public:
	SparkFunModule(const ModuleSection& moduleConfig, TransientConfig& transientConfig, const SecretsReader& secretsConfig);
	virtual ~SparkFunModule();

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

	static float gLum;
	static bool  gLumDirty;
};
