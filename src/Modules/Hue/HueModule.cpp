#include "Modules/Hue/HueModule.h"
#include "Modules/Hue/Sources/Hue.h"

REGISTER_MODULE_FACTORY(Hue, HueModule, HueModule);

void HueModule::AddSources(const ConfigFile& secretsConfig, std::vector<Source*>& sources)
{
	sources.push_back(new HueSource(secretsConfig));
}
