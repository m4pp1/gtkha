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

	struct Item
	{
		enum class EType
		{
			Invalid,
			Song,
			Folder,
		};

		std::string mID; // internal
		std::string mPath;
		EType mType;
		int mTrack = INT32_MAX; // hangover from MPDModule to help sorting
	};

	bool ReadDirectory(const char* dir, std::vector<Item>& outItems);

private:
	const tinyxml2::XMLElement* Request(Helper& helper, const char* cmd, const char* suffixFormat = nullptr, ...);
	const tinyxml2::XMLElement* Extract(Helper& helper, const char* response);
	
	void VisitRoot(std::vector<Item>& outItems);
	void VisitDirectory(const char* dir, std::vector<Item>& outItems);
	void DumpItems(const std::vector<Item>& items) const;

	std::string mServer, mUser, mPassword;
};
