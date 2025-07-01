#include "Modules/Calendar/CalendarModule.h"
#include "Modules/Calendar/Sources/CalendarSource.h"

REGISTER_MODULE_FACTORY(Calendar, CalendarModule, CalendarModule);

void CalendarModule::Details::Read(const SecretsReader& secretsConfig)
{
	const char* sectionName = "calendar";

	mClientID     = secretsConfig.GetValue(sectionName, "ClientID");
	mClientSecret = secretsConfig.GetValue(sectionName, "ClientSecret");
	mRefreshToken = secretsConfig.GetValue(sectionName, "RefreshToken");

	if (mClientID.size() && mClientSecret.size() && mRefreshToken.size())
	{
		// yay
	}
	else
		printf("config section missing values\n"); // TODO: better
}


CalendarModule::CalendarModule(const ModuleSection& moduleConfig, TransientConfig& transientConfig)
	: Module(moduleConfig, transientConfig)
{
}

void CalendarModule::AddSources(const SecretsReader& secretsConfig, std::vector<Source*>& sources)
{
	mDetails.Read(secretsConfig);
}

bool CalendarModule::CreateUINode(const HNode* hNode, LayoutNode* parentLayoutNode, const LayoutNode::InitData& init, const bool bTest, UILayoutNode** outNode)
{
	if (hNode->mName == "calendar")
	{
		if (!bTest) *outNode = parentLayoutNode->CreateChild<CalendarUILayoutNode>(hNode, init);
		return true;
	}

	return false;
}
