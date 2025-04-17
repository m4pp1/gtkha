#pragma once
#include "common.h"
#include "Modules/Module.h"
#include "Contrib/tinyxml2.h"

struct Helper;

class SubsonicDBModule : public Module
{
public:
	SubsonicDBModule(const ModuleSection& moduleConfig, TransientConfig& transientConfig);
	virtual ~SubsonicDBModule();

	virtual void Tick() override;

private:
	const tinyxml2::XMLElement* Request(Helper& helper, const char* cmd, const char* suffixFormat = nullptr, ...);
	const tinyxml2::XMLElement* Extract(Helper& helper, const char* response);
	
	void DumpRoot();
	void DumpDirectory(const char* dir);

	std::string mServer, mUser, mPassword;
};
