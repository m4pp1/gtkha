#include "Modules/Nest/NestModule.h"
#include "Modules/Nest/Sources/Nest.h"

REGISTER_MODULE_FACTORY(Nest, NestModule, NestModule);

NestModule::NestModule(const ModuleSection& moduleConfig, TransientConfig& transientConfig, const SecretsReader& secretsConfig)
	: Module(moduleConfig, transientConfig, secretsConfig)
{
}

void NestModule::AddSources(const SecretsReader& secretsConfig, std::vector<Source*>& sources)
{
	sources.push_back(new NestSource(secretsConfig));
}
