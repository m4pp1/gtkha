#include "Modules/Keep/KeepModule.h"
#include "Util/Config/ConfigFile.h"

REGISTER_MODULE_FACTORY(Keep, KeepModule, KeepModule);

KeepModule::KeepModule(const InitParams& initParams)
	: Module(initParams)
{
	const SecretsReader& secretsConfig = initParams.mSecretsConfig;
	const char* secretsSection = "keep";

	mEMail       = secretsConfig.GetValue(secretsSection, "EMail");
	mMasterToken = secretsConfig.GetValue(secretsSection, "MasterToken");

	std::string cmd = "~/keep/bin/python3 ./scripts/keep.py";
	cmd.append(" --email ");
	cmd.append(mEMail);
	cmd.append(" --token ");
	cmd.append(mMasterToken);
	system(cmd.c_str());
}
