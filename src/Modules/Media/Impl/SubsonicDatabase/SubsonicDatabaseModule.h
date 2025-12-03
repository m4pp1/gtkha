#pragma once
#include "common.h"
#include "Modules/Media/MediaModule.h"
#include "Contrib/tinyxml2.h"

struct Helper;

class SubsonicDatabaseModule : public MediaDatabaseModule
{
public:
	SubsonicDatabaseModule(const InitParams& initParams);
	virtual ~SubsonicDatabaseModule();

	// MediaDatabaseModule
	virtual void LoadSecrets(const SecretsReader& secretsConfig) override;
	virtual void ReadDirectory(const char* dir, std::vector<DirEntry>& outItems) override;
	virtual void Rescan(std::string& dirname) override;
	virtual bool Worker_GetStatus(std::string& outStatus) override;

private:
	const tinyxml2::XMLElement* Request(Helper& helper, const char* cmd, const char* suffixFormat = nullptr, ...);
	const tinyxml2::XMLElement* Extract(Helper& helper, const char* response);
	
	void VisitRoot(std::vector<DirEntry>& outItems);
	void VisitDirectory(const char* dir, std::vector<DirEntry>& outItems);
	void DumpItems(const std::vector<DirEntry>& items) const;
	std::string StreamingURIFromID(const char* id) const;

	bool Scan(const char* verb, int* outCount);

	std::string mServer, mUser, mPassword;
	
	bool mScanning = false, mFirstTick = true;
	std::string mScanText;
};
