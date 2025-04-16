#pragma once
#include "common.h"
#include "Modules/Module.h"

class SubsonicDBModule : public Module
{
public:
	SubsonicDBModule(const ModuleSection& moduleConfig, TransientConfig& transientConfig);
	virtual ~SubsonicDBModule();

	virtual void Tick() override;

private:
	void DumpRoot();
	void DumpDirectory(const char* dir);

	std::string mServer, mUser, mPassword;
};
