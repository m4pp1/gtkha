// https://open-meteo.com/en/docs

#include "Modules/OpenMeteo/OpenMeteoModule.h"
#include "Modules/OpenMeteo/Sources/OpenMeteo.h"
#include "Modules/OpenMeteo/Weather.h"

REGISTER_MODULE_FACTORY(OpenMeteo, OpenMeteoModule, OpenMeteoModule);

OpenMeteoModule::OpenMeteoModule(const ModuleSection& moduleConfig, TransientConfig& transientConfig)
	: Module(moduleConfig, transientConfig)
{
	OpenMeteoIcons::Init();
}

OpenMeteoModule::~OpenMeteoModule()
{
	OpenMeteoIcons::Free();
}

void OpenMeteoModule::AddSources(const SecretsReader& secretsConfig, std::vector<Source*>& sources)
{
	const char* secretsSection = "Weather";
	const char* latitude = nullptr;
	const char* longitude = nullptr;

	if (const char* value = secretsConfig.GetValue(secretsSection, "latitude"))
		latitude = value;

	if (const char* value = secretsConfig.GetValue(secretsSection, "longitude"))
		longitude = value;

	if (longitude && latitude)
	{
		printf("hi!\n");
		float latF = atof(latitude);
		float longF = atof(longitude);

		printf("%.02f,%.02f\n", latF, longF);
		std::vector<WeatherState> data;
		GetWeatherData(latF, longF, data);
	}
	else
	{
		printf("secrets: failed to find either latitude or longitude values in [Weather]\n");
	}

	sources.push_back(new OpenMeteoSource(secretsConfig));
}
