#include "Modules/Keep/KeepModule.h"
#include "Util/Config/ConfigFile.h"

REGISTER_MODULE_FACTORY(Keep, KeepModule, KeepModule);

KeepModule::KeepModule(const InitParams& initParams)
	: Module(initParams)
{
	// you must set this up first, see header comment in python script
	std::string cmd = "~/keep/bin/python3 ./scripts/keep/run.py";
	system(cmd.c_str());
}
