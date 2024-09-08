#include "Modules/Alsa/AlsaModule.h"
#include "Modules/Alsa/Sources/Alsa.h"

REGISTER_MODULE_FACTORY(Alsa, AlsaModule, AlsaModule);

void AlsaModule::AddSources(const SecretsReader& secretsConfig, std::vector<Source*>& sources)
{
	/*sources.push_back(new AlsaSource(secretsConfig));*/
}
