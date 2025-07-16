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
		float mLat, mLon;
	};
	const Details& GetDetails() const { return mDetails; }

private:
	Details mDetails;
};
