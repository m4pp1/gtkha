#pragma once
#include "common.h"
#include "Modules/Module.h"
#include <glib.h>

class MPRISPlayerModule : public Module
{
public:
	MPRISPlayerModule(const ModuleSection& moduleConfig, TransientConfig& transientConfig);
	virtual ~MPRISPlayerModule();

	virtual void Tick() override;

private:
	GList* mPlayers;
};
