#pragma once
#include "Modules/Media/MediaModule.h"

class MPDDatabaseModule : public MediaDatabaseModule
{
public:
	MPDDatabaseModule(const InitParams& initParams);

	virtual void ReadDirectory(const char* dirname, std::vector<DirEntry>& outDirEntries) override;
	virtual void Rescan(std::string& dirname) override;
};