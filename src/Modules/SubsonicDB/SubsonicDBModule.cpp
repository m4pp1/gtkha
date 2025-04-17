#include "Modules/SubsonicDB/SubsonicDBModule.h"
#include "Util/Curl.h"
#include <stdarg.h>

using namespace tinyxml2;

REGISTER_MODULE_FACTORY(SubsonicDB, SubsonicDBModule, SubsonicDBModule);

const char* ApiVersion = "1.12.0";
const char* ClientName = "gtkhaSubsonic";

struct Helper
{
	tinyxml2::XMLDocument mDoc;
	Curl mCurl;
};

SubsonicDBModule::SubsonicDBModule(const ModuleSection& moduleConfig, TransientConfig& transientConfig)
	: Module(moduleConfig, transientConfig)
{
	// TODO: read from config
	mServer = "http://odroid:4747";
	mUser = "admin";
	mPassword = "admin";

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

	DumpRoot();

	DumpDirectory("al-2007");
	// same again for a dir we got above, which we know has subdirectories in it
	DumpDirectory("al-2059");
	// same again for a dir we got above (just holds files)
	DumpDirectory("al-2060");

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

SubsonicDBModule::~SubsonicDBModule()
{
}

// TODO:
// - generic thing to form messages
// - generic thing to check status is sane, and report errors, before we try to process any data
// - obviously make password stuff less awful
// - DumpRoot() and DumpDirectory() should be outputting some DirEntry type, probably we want some media type filtering too

const XMLElement* SubsonicDBModule::Request(Helper& helper, const char* cmd, const char* suffixFormat, ...)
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

	printf("%s\n", buffer);

	return Extract(helper, buffer);
}

const tinyxml2::XMLElement* SubsonicDBModule::Extract(Helper& helper, const char* response)
{
	Curl& curl = helper.mCurl;
	std::string reply = curl.Get(response, nullptr, false);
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
void SubsonicDBModule::DumpRoot()
{
	Curl curl;
	char text[256];
	std::string reply;

	sprintf(text, "%s/rest/getIndexes.view?u=%s&p=%s&v=%s&c=%s", mServer.c_str(), mUser.c_str(), mPassword.c_str(), ApiVersion, ClientName);
	printf("%s\n", text);
	reply = curl.Get(text, nullptr, false);
	printf("%s\n", reply.c_str());

	XMLDocument doc;
	doc.Parse(reply.c_str());
	if (const XMLElement* response = doc.FirstChildElement("subsonic-response"))
	{
		if (const XMLElement* indexes = response->FirstChildElement("indexes"))
		{
			for(const XMLElement* index = indexes->FirstChildElement("index"); index; index = index->NextSiblingElement("index"))
			{
				const char* name = index->Attribute("name");
				printf("%s\n", name);

				for(const XMLElement* artist = index->FirstChildElement("artist"); artist; artist = artist->NextSiblingElement("artist"))
				{
					const char* id = artist->Attribute("id");
					const char* name = artist->Attribute("name");
					int albumCount = artist->IntAttribute("albumCount");

					printf("%s: %s (%d)\n", id, name, albumCount);
				}

				// i don't get these, though they are listed in the examples: https://www.subsonic.org/pages/inc/api/examples/indexes_example_1.xml
				for(const XMLElement* child = index->FirstChildElement("child"); child; child = child->NextSiblingElement("child"))
				{
					// title/album/artist/track/year/genre/coverArt/size/contentType/suffix/duration/bitRate/path
					const char* id = child->Attribute("id");
					const char* name = child->Attribute("name");
					bool isDir = child->BoolAttribute("isDir");

					printf("%s: %s (%s)\n", id, name, isDir ? "dir" : "file");
				}
			}
		}
	}
}

// getMusicDirectory() says it can take values "Obtained by calls to getIndexes or getMusicDirectory"
// idk what else to do with the top-level data from getIndexes, as they are tag 'artist' but not an artist and named 'al-' but not an album
// - yup, seems to work
void SubsonicDBModule::DumpDirectory(const char* dir)
{
	Curl curl;
	char text[256];
	std::string reply;

	sprintf(text, "%s/rest/getMusicDirectory.view?u=%s&p=%s&v=%s&c=%s&id=%s", mServer.c_str(), mUser.c_str(), mPassword.c_str(), ApiVersion, ClientName, dir);
	printf("%s\n", text);
	reply = curl.Get(text, nullptr, false);
	printf("%s\n", reply.c_str());

	XMLDocument doc;
	doc.Parse(reply.c_str());
	if (const XMLElement* response = doc.FirstChildElement("subsonic-response"))
	{
		if (const XMLElement* directory = response->FirstChildElement("directory"))
		{
			for(const XMLElement* child = directory->FirstChildElement("child"); child; child = child->NextSiblingElement("child"))
			{
				const char* id = child->Attribute("id");
				const char* title = child->Attribute("title");
				bool isDir = child->BoolAttribute("isDir");
				const char* path = child->Attribute("path");

				printf("%s: %s (%s) -> %s\n", id, title, isDir ? "dir" : "file", path);
				// child may have 'artists' beneath it
			}
		}
	}
}

void SubsonicDBModule::Tick()
{
}
