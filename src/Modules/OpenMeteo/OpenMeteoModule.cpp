// https://open-meteo.com/en/docs

#include "Modules/OpenMeteo/OpenMeteoModule.h"
#include "Modules/OpenMeteo/Nodes/OpenMeteo.h"
#include "Modules/OpenMeteo/Weather.h"
#include "Util/Config/ConfigFile.h"

REGISTER_MODULE_FACTORY(OpenMeteo, OpenMeteoModule, OpenMeteoModule);

const char* OpenMeteoModule::SecretsSectionName = "Weather";

void OpenMeteoModule::Details::Read(const SecretsReader& secretsConfig)
{
	const char* latitude = nullptr;
	const char* longitude = nullptr;

	if (const char* value = secretsConfig.GetValue(OpenMeteoModule::SecretsSectionName, "latitude"))
		latitude = value;

	if (const char* value = secretsConfig.GetValue(OpenMeteoModule::SecretsSectionName, "longitude"))
		longitude = value;

	if (longitude && latitude)
	{
		mLat = atof(latitude);
		mLon = atof(longitude);

		#if 0 // debug
		printf("%.02f,%.02f\n", mLat, mLon);
		std::vector<WeatherState> data;
		GetWeatherData(mLat, mLon, data);
		#endif
	}
	else
	{
		printf("secrets: failed to find either latitude or longitude values in [Weather]\n");
	}
}


OpenMeteoModule::OpenMeteoModule(const InitParams& initParams)
	: Module(initParams)
{
	OpenMeteoIcons::Init();

	if (!initParams.mSecretsConfig.SectionExists(SecretsSectionName))
	{
		bool defaultLonLatIfNoSecrets = false;
		initParams.mModuleConfig.GetBool("defaultLonLatIfNoSecrets", defaultLonLatIfNoSecrets);
		if (defaultLonLatIfNoSecrets)
			return;
	}

	mDetails.Read(initParams.mSecretsConfig);
}

OpenMeteoModule::~OpenMeteoModule()
{
	OpenMeteoIcons::Free();
}

bool OpenMeteoModule::CreateUINode(const HNode* hNode, LayoutNode* parentLayoutNode, const LayoutNodeInitData& init, const bool bTest, UILayoutNode** outNode)
{
	if (hNode->mName == "openMeteo")
	{
		if (!bTest) *outNode = parentLayoutNode->CreateChild<OpenMeteoLargeUILayoutNode>(hNode, init);
		return true;
	}
	else if (hNode->mName == "openMeteoSmall")
	{
		if (!bTest) *outNode = parentLayoutNode->CreateChild<OpenMeteoSimpleUILayoutNode>(hNode, init);
		return true;
	}

	return false;
}
