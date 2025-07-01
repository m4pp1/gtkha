#pragma once
#include "common.h"
#include "Modules/Module.h"

class OpenMeteoModule : public Module
{
public:
	OpenMeteoModule(const ModuleSection& moduleConfig, TransientConfig& transientConfig);
	~OpenMeteoModule();

    virtual void AddSources(const SecretsReader& secretsConfig, std::vector<Source*>& sources) override;
	virtual bool CreateUINode(const HNode* hNode, LayoutNode* parentLayoutNode, const LayoutNode::InitData& init, const bool bTest, UILayoutNode** outNode) override;

	void GetCoordinates(float& lat, float& lon) const
	{
		lat = mLat;
		lon = mLon;
	}

private:
	float mLat, mLon;
};
