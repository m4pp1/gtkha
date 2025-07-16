#include "Modules/Nest/NestModule.h"
#include "Modules/Nest/Sources/Nest.h"

REGISTER_MODULE_FACTORY(Nest, NestModule, NestModule);

void NestModule::AddSources(const SecretsReader& secretsConfig, std::vector<Source*>& sources)
{
	sources.push_back(new NestSource(secretsConfig));
}
