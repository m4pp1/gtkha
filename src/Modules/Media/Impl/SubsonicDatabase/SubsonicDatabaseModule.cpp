#include "Modules/Media/Impl/SubsonicDatabase/SubsonicDatabaseModule.h"
#include "Util/Config/ConfigFile.h"
#include "Util/Curl.h"
#include <stdarg.h>

using namespace tinyxml2;

REGISTER_MODULE_FACTORY(SubsonicDatabase, MediaDatabaseModule, SubsonicDatabaseModule);

const char* ApiVersion = "1.12.0";
const char* ClientName = "gtkhaSubsonic";

const char* SectionName = "subsonic";

constexpr bool RequestVerbose = false;
constexpr bool VisitVerbose = false;

struct Helper
{
	tinyxml2::XMLDocument mDoc;
	Curl mCurl;
};

SubsonicDatabaseModule::SubsonicDatabaseModule(const InitParams& initParams)
	: MediaDatabaseModule(initParams)
{
}

void SubsonicDatabaseModule::LoadSecrets(const SecretsReader& secretsConfig)
{
	mServer = secretsConfig.GetValue(SectionName, "server");
	mUser = secretsConfig.GetValue(SectionName, "user");
	mPassword = secretsConfig.GetValue(SectionName, "password");

#if 0
	Curl curl;
	char text[256];
	std::string reply;
	Helper helper;

	// generic ping test to check login works
	{
		if (const tinyxml2::XMLElement* element = Request(helper, "ping"))
		{
			if (const char* status = element->Attribute("status"))
			{
				printf("%s\n", status);
			}
		}
	}

	// top level getMusicFolders, this is just whatever folders you have registered
	// note that musicFolders are not directories
	{
		if (const XMLElement* response = Request(helper, "getMusicFolders"))
		{
			if (const XMLElement* folders = response->FirstChildElement("musicFolders"))
			{
				for(const XMLElement* folder = folders->FirstChildElement("musicFolder"); folder; folder = folder->NextSiblingElement("musicFolder"))
				{
					int id = folder->IntAttribute("id", -1);
					const char* name = folder->Attribute("name");

					printf("%d: %s\n", id, name);
				}
			}
		}
	}

	std::vector<Item> outItems;
	VisitRoot(outItems);
	DumpItems(outItems);

	outItems.clear();
	VisitDirectory("al-2007", outItems);
	DumpItems(outItems);

	// same again for a dir we got above, which we know has subdirectories in it
	outItems.clear();
	VisitDirectory("al-2059", outItems);
	DumpItems(outItems);

	// same again for a dir we got above (just holds files)
	outItems.clear();
	VisitDirectory("al-2060", outItems);
	DumpItems(outItems);

	// for an arbitrary pathed directory
	outItems.clear();
	//ReadDirectory("bandcamp/Various Artists/Disco (in aid of MAP) (2024)", outItems);
	//ReadDirectory("bandcamp", outItems);
	ReadDirectory("", outItems);
	DumpItems(outItems);
#endif

#if 0 // meh, we can walk directories
	// get _artists_ instead
	// - this seems to ignore the hierarchy and just get them from any level
	// - i suspect this will get artists who just have one track on a VA album
	{
		sprintf(text, "%s/rest/getArtists.view?u=%s&p=%s&v=%s&c=%s&musicFolderId=%d", mServer.c_str(), mUser.c_str(), mPassword.c_str(), ApiVersion, ClientName, 0);
		printf("%s\n", text);
		reply = curl.Get(text, nullptr, false);
		printf("%s\n", reply.c_str());

		XMLDocument doc;
		doc.Parse(reply.c_str());
		if (const XMLElement* response = doc.FirstChildElement("subsonic-response"))
		{
			// TODO:
		}
	}

	// get an artist by id (gets albums)
	{
		//sprintf(text, "%s/rest/getArtist.view?u=%s&p=%s&v=%s&c=%s&id=%s", mServer.c_str(), mUser.c_str(), mPassword.c_str(), ApiVersion, ClientName, "al-2007"); // (fail) artist from getIndexes
		sprintf(text, "%s/rest/getArtist.view?u=%s&p=%s&v=%s&c=%s&id=%s", mServer.c_str(), mUser.c_str(), mPassword.c_str(), ApiVersion, ClientName, "ar-18"); // artist from getArtists
		printf("%s\n", text);
		reply = curl.Get(text, nullptr, false);
		printf("%s\n", reply.c_str());

		XMLDocument doc;
		doc.Parse(reply.c_str());
		if (const XMLElement* response = doc.FirstChildElement("subsonic-response"))
		{
			if (const XMLElement* artist = response->FirstChildElement("artist"))
			{
				for(const XMLElement* album = artist->FirstChildElement("album"); album; album = album->NextSiblingElement("album"))
				{
					// title, album
					const char* id = artist->Attribute("id");
					const char* name = album->Attribute("name");
					printf("%s\n", name);
				}
			}
		}
	}

	// get an album we got from the first artist (gets tracks)
	{
		//sprintf(text, "%s/rest/getAlbum.view?u=%s&p=%s&v=%s&c=%s&id=%s", mServer.c_str(), mUser.c_str(), mPassword.c_str(), ApiVersion, ClientName, "al-2007"); // (fail) get album from the weird al- artists which we get from getIndexes
		sprintf(text, "%s/rest/getAlbum.view?u=%s&p=%s&v=%s&c=%s&id=%s", mServer.c_str(), mUser.c_str(), mPassword.c_str(), ApiVersion, ClientName, "al-49"); // get first album from artist ar-18
		printf("%s\n", text);
		reply = curl.Get(text, nullptr, false);
		printf("%s\n", reply.c_str());

		XMLDocument doc;
		doc.Parse(reply.c_str());
		if (const XMLElement* response = doc.FirstChildElement("subsonic-response"))
		{
			if (const XMLElement* album = response->FirstChildElement("album"))
			{
				for(const XMLElement* song = album->FirstChildElement("song"); song; song = song->NextSiblingElement("song"))
				{
					// title, album
					int track = song->IntAttribute("track");
					const char* id = song->Attribute("id");
					const char* title = song->Attribute("title");
					printf("%d: %s\n", track, title);
				}
			}
		}
	}
#endif	
}

SubsonicDatabaseModule::~SubsonicDatabaseModule()
{
}

// ideally we'd have some kind of (flushable) caching here i guess as this is presumably going to get quite slow in deep folders
void SubsonicDatabaseModule::ReadDirectory(const char* dir, std::vector<DirEntry>& outItems)
{
	// we'll traverse the path, increase curDir to point at the subdirectory we've traversed to
	// however, all requests require the full path, so will still use dirCopy (the full path, to the point we've traversed)
	std::string dirCopy(dir);
	char* curDir = (char*)dirCopy.c_str();

	VisitRoot(outItems);
	while(*curDir)
	{
		char* end = strchr(curDir, '/');
		if (end)
			*end = 0;

		const char* id = nullptr;
		for(const DirEntry& item : outItems)
			if (!strcmp(item.mName.c_str(), curDir))
				id = item.mID.c_str();

		if (!id)
			return;

		outItems.clear();
		VisitDirectory(id, outItems);
	
		if (end)
		{
			// restore the slash and continue traversing
			curDir = end + 1;
			*end = '/';
		}
		else
		{
			// we're done
			break;
		}
	}
}

// TODO:
// x generic thing to form messages
// x generic thing to check status is sane, and report errors, before we try to process any data
// - obviously make password stuff less awful
// x DumpRoot() and DumpDirectory() should be outputting some DirEntry type, probably we want some media type filtering too

const XMLElement* SubsonicDatabaseModule::Request(Helper& helper, const char* cmd, const char* suffixFormat, ...)
{
    constexpr size_t BufferSize = 1000;
    char buffer[BufferSize];

	snprintf(buffer, BufferSize, "%s/rest/%s.view?u=%s&p=%s&v=%s&c=%s", mServer.c_str(), cmd, mUser.c_str(), mPassword.c_str(), ApiVersion, ClientName);

	if (suffixFormat)
	{
		size_t len = strlen(buffer);
		snprintf(buffer + len, BufferSize - len, "&");
		len = strlen(buffer);

		va_list va;
		va_start(va, suffixFormat);
		vsnprintf(buffer + len, BufferSize - len, suffixFormat, va);
		va_end(va);
	}

	if (RequestVerbose)
		printf("%s\n", buffer);

	return Extract(helper, buffer);
}

const tinyxml2::XMLElement* SubsonicDatabaseModule::Extract(Helper& helper, const char* response)
{
	Curl& curl = helper.mCurl;
	std::string reply = curl.Get(response, nullptr, false);
	if (RequestVerbose)
		printf("%s\n", reply.c_str());

	XMLDocument& doc = helper.mDoc;
	if (doc.Parse(reply.c_str()) == XML_SUCCESS)
	{
		if (const XMLElement* response = doc.FirstChildElement("subsonic-response"))
		{
			if (const char* status = response->Attribute("status"))
			{
				if (!strcmp(status, "ok"))
				{
					return response;
				}
			}
		}	
	}

	return nullptr;
}

// get indexes
// - these can be filtered by musicFolderId - but tbh it's probably not worth it
// - this gets the topmost level, we have the index name (which tbdh we can ignore as it's just # or a letter)
// - beneath that we have an 'artist' block for each child (which is actually a "music folder" id we can pass to getMusicDirectory)
//   (see notes in artists about all the things it isn't :P)
void SubsonicDatabaseModule::VisitRoot(std::vector<DirEntry>& outItems)
{
	Helper helper;
	if (const XMLElement* response = Request(helper, "getIndexes"))
	{
		if (const XMLElement* indexes = response->FirstChildElement("indexes"))
		{
			for(const XMLElement* index = indexes->FirstChildElement("index"); index; index = index->NextSiblingElement("index"))
			{
				const char* indexName = index->Attribute("name");

				if (VisitVerbose)
					printf("%s\n", indexName);

				for(const XMLElement* artist = index->FirstChildElement("artist"); artist; artist = artist->NextSiblingElement("artist"))
				{
					const char* id = artist->Attribute("id");
					const char* name = artist->Attribute("name");
					int albumCount = artist->IntAttribute("albumCount");

					if (VisitVerbose)
						printf("%s: %s (%d)\n", id, name, albumCount);

					DirEntry item;
					item.mID = id;
					item.mName = name;
					item.mIsDir = true;
					item.mURIType = DirEntry::EURIType::StreamURI;
					item.mURI = StreamingURIFromID(id);
					outItems.push_back(item);
				}

				#if 0 // i don't get these, though they are listed in the examples: https://www.subsonic.org/pages/inc/api/examples/indexes_example_1.xml
				for(const XMLElement* child = index->FirstChildElement("child"); child; child = child->NextSiblingElement("child"))
				{
					// title/album/artist/track/year/genre/coverArt/size/contentType/suffix/duration/bitRate/path
					const char* id = child->Attribute("id");
					const char* name = child->Attribute("name");
					bool isDir = child->BoolAttribute("isDir");

					printf("%s: %s (%s)\n", id, name, isDir ? "dir" : "file");
				}
				#endif
			}
		}
	}
}

// getMusicDirectory() says it can take values "Obtained by calls to getIndexes or getMusicDirectory"
// idk what else to do with the top-level data from getIndexes, as they are tag 'artist' but not an artist and named 'al-' but not an album
// - yup, seems to work
void SubsonicDatabaseModule::VisitDirectory(const char* dir, std::vector<DirEntry>& outItems)
{
	Helper helper;
	if (const XMLElement* response = Request(helper, "getMusicDirectory", "id=%s", dir))
	{
		if (const XMLElement* directory = response->FirstChildElement("directory"))
		{
			for(const XMLElement* child = directory->FirstChildElement("child"); child; child = child->NextSiblingElement("child"))
			{
				const char* id = child->Attribute("id");
				const char* title = child->Attribute("title");
				bool isDir = child->BoolAttribute("isDir");
				const char* path = child->Attribute("path");
				const char* contentType = child->Attribute("contentType");
				const char* track = child->Attribute("track");

				if (VisitVerbose)
					printf("%s: %s (%s) -> %s\n", id, title, isDir ? "dir" : "file", path);
				// note: child may have 'artists' element beneath it

				if (path)
					if (const char* pathTail = strrchr(path, '/'))
						path = pathTail + 1;

				if (isDir || (contentType && !strncmp(contentType, "audio/", 6)))
				{
					DirEntry item;
					item.mName = isDir ? title : path;
					item.mID = id;
					item.mIsDir = isDir;
					item.mURIType = DirEntry::EURIType::StreamURI;
					item.mURI = StreamingURIFromID(id);
					if (track)
						item.mTrack = atoi(track);
					outItems.push_back(item);
				}
			}
		}
	}
}

void SubsonicDatabaseModule::DumpItems(const std::vector<DirEntry>& items) const
{
	for(const DirEntry& item : items)
		printf("%s%s (%s)\n", item.mName.c_str(), item.mIsDir ? "/" : "", item.mURI.c_str());
	printf("\n");
}

std::string SubsonicDatabaseModule::StreamingURIFromID(const char* id) const
{
	char url[256];
	sprintf(url, "%s/rest/stream?c=%s&f=json&id=%s&p=%s&u=%s&v=%s", mServer.c_str(), ClientName, id, mUser.c_str(), mPassword.c_str(), ApiVersion);
	return url;
}

// note: this function called with both startScan and getScanStatus verbs
bool SubsonicDatabaseModule::Scan(const char* verb, int* outCount)
{
	Helper helper;
	if (const tinyxml2::XMLElement* response = Request(helper, verb))
		if (const tinyxml2::XMLElement* scanStatus = response->FirstChildElement("scanStatus"))
			if (scanStatus->BoolAttribute("scanning"))
			{
				mScanning = true;

				int count = scanStatus->IntAttribute("count");
				//printf("Subsonic: scanning %d\n", count);
				if (outCount) *outCount = count;
				return true;
			}

	mScanning = false;
	return false;
}

// Scan() replies quickly (<50ms), but that's way too much to work to do on the main thread if we want a 20fps camera camera feed elsewhere
bool SubsonicDatabaseModule::Worker_GetStatus(std::string& outStatus)
{
	// keep code inside 'mScanning' check, as server writes to journalctl log each getScanStatus
	if (mScanning || mFirstTick)
	{
		mFirstTick = false;

		// note: Scan() will clear 'mScanning' when the scan has completed
		int numScanned;
		if (Scan("getScanStatus", &numScanned))
		{
			char cstr[64];
			snprintf(cstr, sizeof(cstr), "scan: %d", numScanned);
			outStatus = mScanText;
			return true;
		}
	}

	return false;
}

void SubsonicDatabaseModule::Rescan(std::string& dirname)
{
	printf("SubsonicDatabaseModule::Rescan\n");

	// pure subsonic interface doesn't support specifying a path
	// but incremental scans are pretty fast, especially with something like gonic
	Scan("startScan", nullptr);
}
