#include "Modules/Media/MediaModule.h"
#include "Modules/Media/Sources/MediaMain.h"
#include "Modules/Media/Sources/MediaVolume.h"
#include "Modules/Media/Sources/MediaChooser.h"
#include "Modules/Media/Sources/MediaHost.h"
#include "Layout/Node/Container/StackContainerLayoutNode.h"
#include "Layout/Layout.h"
#include "Util/Config/ModulesReader.h"
#include "Util/Config/ConfigFile.h"
#include "Util/URLDecode.h"

REGISTER_MODULE_FACTORY(Media, MediaModule, MediaModule);

MediaModule::MediaModule(const InitParams& initParams)
	: Module(initParams)
	, mTransientConfig(initParams.mTransientConfig)
{
	RegisterForTick(initParams.mRefreshHandler);

	const char* rootFolder = initParams.mModuleConfig.GetValue("root");
	assert(rootFolder);
	assert(strlen(rootFolder));
	mRoot = rootFolder;
	if (mRoot[mRoot.length() - 1] != '/')
		mRoot.append("/");

	ReadINI();

	mPlayer = ModuleRegistry::Static_Find<MediaPlayerModule>();
	assertm(mPlayer, "MediaModule: no MediaPlayerModule loaded");

	mDatabase = ModuleRegistry::Static_Find<MediaDatabaseModule>();
	if (mPlayer->NeedsDatabase())
		assertm(mDatabase, "MediaModule: player %s requires a MediaDatabaseModule\n", mPlayer->GetName().c_str());

	if ((mWebServer = ModuleRegistry::Static_Find<WebServerModule>()) != nullptr)
		mWebServer->RegisterHook(this);
}

MediaModule::~MediaModule()
{
	if (mWebServer)
		mWebServer->UnregisterHook(this);
}

void MediaModule::ReadINI()
{
	if (const char* value = mTransientConfig.ReadValue("mpd", "folder"))
		mLastFolder = value;

	if (const char* value = mTransientConfig.ReadValue("mpd", "lastWebHookURL"))
		mLastWebHookURL = value;
}

void MediaModule::WriteINI()
{
	mTransientConfig.SetValue("mpd", "folder", mLastFolder.c_str());
	mTransientConfig.SetValue("mpd", "lastWebHookURL", mLastWebHookURL.c_str());
}

void MediaModule::InitMainWindow(const InitMainWindowState& initMainWindowState)
{
	mStackLayoutNode = (StackContainerLayoutNode*)Layout_Search("stack");
}

void MediaModule::AddSources(const SecretsReader& secretsConfig, std::vector<Source*>& sources)
{
	if (mDatabase)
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
	else if (hNode->mName == "mediahost")
	{
		if (!bTest)
		{
			mMediaHostUILayoutNode = parentLayoutNode->CreateChild<MediaHostUILayoutNode>(hNode, init);
			*outNode = mMediaHostUILayoutNode;
		}
		return true;
	}

	return false;
}

// https://github.com/MusicPlayerDaemon/libmpdclient/blob/master/src/example.c
void MediaModule::Main_Tick(float dt)
{
	GetPlayer().UpdateState();
}

void MediaModule::PauseToggled()
{
	// this is initiated from the bluetooth pause button:
	// - if we're stopped, it indicates we want something else to handle the pause (eg. browser)
	//   ie. we definitely shouldn't start playback
	// MediaPlayerModule::TogglePause() is also called when we actually click MediaMain's pause button
	// - in that case, we won't be called and the toggle will be interpreted as a request to restart playback
	if (GetPlayer().GetState().mTrackCur == -1)
		return;

	GetPlayer().TogglePause();
}

// taken from commented out code in PlayDirectory()
void MediaModule::ReadDirectory(const std::string& path, std::vector<MediaDatabaseModule::DirEntry>& outDirEntries)
{
	if (mDatabase)
	{
		const char* dirname = path.c_str();
		// skip the root, except the trailing slash
		dirname += mRoot.length() - 1;
		// if there is a trailing slash (we're not in the root), skip it
		if (*dirname == '/')
			dirname++;
		
		mDatabase->ReadDirectory(dirname, outDirEntries);
	}

	mLastFolder = path;
}

std::string MediaModule::Inject() const
{
	std::string html;

	html = "MediaModule: ";

	html += "<a href='play'>unpause</a> | ";
	html += "<a href='pause'>pause</a> | ";

	html += "play: ";

	// forms give us free urlencode()
	// inline prevents the line break
	html += "<form name='input' action='/url' method='get' style='display: inline'>\n"; // target='_blank' to open new page
	html += "  <input type='text' value='" + mLastWebHookURL + "' name='data' size='30' />\n";
	html += "  <input type='submit' value='Submit' />\n";
	html += "</form>\n";

	html += "<br>\n";

	return html;
}

bool MediaModule::Respond(const char* url)
{
	if (!strcmp(url, "play"))
	{
		GetPlayer().SetPlaying(true);
		printf("play\n");
		return true;
	}
	else if (!strcmp(url, "pause"))
	{
		GetPlayer().SetPlaying(false);
		printf("pause\n");
		return true;
	}
	else
	{
		const char* urlHead = "url?data=";
		if (!strncmp(url, urlHead, strlen(urlHead)))
		{
			char* data = (char*)url + strlen(urlHead);
			if (*data && URLDecodeInplace(data))
			{
				printf("playing %s\n", data);

				MediaDatabaseModule::DirEntry entry;
				entry.mInDatabase = false;
				entry.mURIType = MediaDatabaseModule::DirEntry::EURIType::StreamURI;
				entry.mURI = data;
				entry.mIsVideo = true; // hacky guess for now. TODO: we could use a series of url regex to decide this (eg. youtube, twitch vs soundcloud)
				
				std::vector<MediaDatabaseModule::DirEntry> entries;
				entries.push_back(entry);

				mPlayer->PlayFiles(entries);

				if (entry.mIsVideo)
				{
					assert(mStackLayoutNode);
					assert(mMediaHostUILayoutNode);
					mStackLayoutNode->SetPageContainingLayoutNode(mMediaHostUILayoutNode);
				}

				mLastWebHookURL = data;
				ConfigChanged();
			}
			else
				printf("null or url decode failed: %s\n", data);

			return true;
		}
	}

	return false;
}

void MediaPlayerModule::Duck(int delta)
{
	constexpr float DuckAmount = 0.25f;

	assert(delta);
	mDuckCount += delta;
	if (mDuckCount > 0)
		mDuckMul = DuckAmount;
	else if (!mDuckCount)
		mDuckMul = 1.0f;

	SetVolume(mState.mVolume);
}
