#include "Modules/Media/MediaModule.h"
#include "Modules/Media/Sources/MediaMain.h"
#include "Modules/Media/Sources/MediaVolume.h"
#include "Modules/Media/Sources/MediaChooser.h"
#include "Util/Config/ModulesReader.h"
#include "Util/Config/ConfigFile.h"
#include "Device/Refresh.h"

#include <sys/stat.h>
#include <dirent.h>

REGISTER_MODULE_FACTORY(Media, MediaModule, MediaModule);

MediaModule::MediaModule(const ModuleSection& moduleConfig, TransientConfig& transientConfig, const SecretsReader& secretsConfig)
	: Module(moduleConfig, transientConfig, secretsConfig)
	, mTransientConfig(transientConfig)
{
	RegisterForTick(RefreshHandler::Static_Get()); // fixme: should be passed RefreshHandler, then we don't need the include Refresh.h either

	const char* rootFolder = moduleConfig.GetValue("root");
	assert(rootFolder);
	assert(strlen(rootFolder));
	mRoot = rootFolder;
	if (mRoot[mRoot.length() - 1] != '/')
		mRoot.append("/");

	ReadINI();

	mPlayer = ModuleRegistry::Static_Find<MediaPlayerModule>();
	assertm(mPlayer, "MediaModule: no MediaPlayerModule loaded");

	mDatabase = ModuleRegistry::Static_Find<MediaDatabaseModule>();
	assertm(mDatabase, "MediaModule: no MediaDatabaseModule loaded");
}

void MediaModule::ReadINI()
{
	if (const char* value = mTransientConfig.ReadValue("mpd", "folder"))
		mLastFolder = value;
}

void MediaModule::WriteINI()
{
	mTransientConfig.SetValue("mpd", "folder", mLastFolder.c_str());
}

void MediaModule::AddSources(const SecretsReader& secretsConfig, std::vector<Source*>& sources)
{
	mDatabase->LoadSecrets(secretsConfig);

	sources.push_back(new MediaVolumeSource (secretsConfig, *this));
}

bool MediaModule::CreateUINode(const HNode* hNode, LayoutNode* parentLayoutNode, const LayoutNodeInitData& init, const bool bTest, UILayoutNode** outNode)
{
	if (hNode->mName == "chooser")
	{
		if (!bTest) *outNode = parentLayoutNode->CreateChild<MediaChooserUILayoutNode>(hNode, init);
		return true;
	}
	else if (hNode->mName == "mpdmain")
	{
		if (!bTest) *outNode = parentLayoutNode->CreateChild<MediaMainUILayoutNode>(hNode, init);
		return true;
	}

	return false;
}

// https://github.com/MusicPlayerDaemon/libmpdclient/blob/master/src/example.c
void MediaModule::Main_Tick()
{
	GetPlayer().UpdateState();
}

// taken from commented out code in PlayDirectory()
void MediaModule::ReadDirectory(const std::string& path, std::vector<MediaDatabaseModule::DirEntry>& outDirEntries)
{
	const char* dirname = path.c_str();
	// skip the root, except the trailing slash
	dirname += mRoot.length() - 1;
	// if there is a trailing slash (we're not in the root), skip it
	if (*dirname == '/')
		dirname++;
	
	mDatabase->ReadDirectory(dirname, outDirEntries);

	mLastFolder = path;
}
