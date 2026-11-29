#include "Modules/Keep/KeepModule.h"
#include "Util/Config/ConfigFile.h"

REGISTER_MODULE_FACTORY(Keep, KeepModule, KeepModule);

KeepModule::KeepModule(const InitParams& initParams)
	: Module(initParams)
{
	std::string cmd = "~/keep/bin/python3 ./scripts/keep.py";
	system(cmd.c_str());
}
