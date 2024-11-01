#include "Modules/Calendar/CalendarModule.h"
#include "Modules/Calendar/Sources/CalendarSource.h"

REGISTER_MODULE_FACTORY(Calendar, CalendarModule, CalendarModule);

CalendarModule::CalendarModule(const ModuleSection& moduleConfig, TransientConfig& transientConfig)
	: Module(moduleConfig, transientConfig)
{
}

void CalendarModule::AddSources(const SecretsReader& secretsConfig, std::vector<Source*>& sources)
{
	sources.push_back(new CalendarSource(secretsConfig));
}
