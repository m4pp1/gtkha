#pragma once
#include "common.h"
#include "Modules/Module.h"
#include "Util/Exec.h"

class KeepModule : public Module
{
public:
	KeepModule(const InitParams& initParams);

	virtual bool CreateUINode(const HNode* hNode, LayoutNode* parentLayoutNode, const LayoutNodeInitData& init, const bool bTest, UILayoutNode** outNode) override;

private:
};
