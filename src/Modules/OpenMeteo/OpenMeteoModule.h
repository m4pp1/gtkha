#pragma once
#include "common.h"
#include "Modules/Module.h"

class OpenMeteoModule : public Module
{
public:
	OpenMeteoModule(const InitParams& initParams);
	~OpenMeteoModule();

	virtual bool CreateUINode(const HNode* hNode, LayoutNode* parentLayoutNode, const LayoutNodeInitData& init, const bool bTest, UILayoutNode** outNode) override;

	struct Details
	{
		void Read(const SecretsReader& secretsConfig);
		float mLat = 0;
		float mLon = 0;
	};
	const Details& GetDetails() const { return mDetails; }

private:
	static const char* SecretsSectionName;
	Details mDetails;
};
