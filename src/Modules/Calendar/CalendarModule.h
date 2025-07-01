#pragma once
#include "common.h"
#include "Modules/Module.h"

class CalendarModule : public Module
{
public:
	CalendarModule(const ModuleSection& moduleConfig, TransientConfig& transientConfig);

    virtual void AddSources(const SecretsReader& secretsConfig, std::vector<Source*>& sources) override;
	virtual bool CreateUINode(const HNode* hNode, LayoutNode* parentLayoutNode, const LayoutNode::InitData& init, const bool bTest, UILayoutNode** outNode) override;

	struct Details
	{
		void Read(const SecretsReader& secretsConfig);
		std::string mClientID, mClientSecret, mRefreshToken;
	};
	const Details& GetDetails() const { return mDetails; }

private:
	Details mDetails;
};
