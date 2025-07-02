#include "Modules/Media/Impl/MPD/MPDDatabaseModule.h"
#include <mpd/connection.h>
#include <mpd/entity.h>
#include <mpd/queue.h>
#include <mpd/database.h>

REGISTER_MODULE_FACTORY(MPDDatabase, MediaDatabaseModule, MPDDatabaseModule);

MPDDatabaseModule::MPDDatabaseModule(const ModuleSection& moduleConfig, TransientConfig& transientConfig, const SecretsReader& secretsConfig)
	: MediaDatabaseModule(moduleConfig, transientConfig, secretsConfig)
{
}

void MPDDatabaseModule::ReadDirectory(const char* dirname, std::vector<DirEntry>& outDirEntries)
{
	// reading songs in folder, with meta example
	if (mpd_connection* conn = mpd_connection_new(NULL, 0, 0))
	{
		bool ok = mpd_send_list_meta(conn, dirname);

		// matches CHECK_CONNECTION macro
		if (mpd_connection_get_error(conn))
		{
			printf("%s", mpd_connection_get_error_message(conn));
		}
		else
		{
			while(mpd_entity* entity = mpd_recv_entity(conn))
			{
				mpd_entity_type type = mpd_entity_get_type(entity);
				const char* uri = nullptr;
				int track = -1;

				switch(type)
				{
				case MPD_ENTITY_TYPE_SONG:
					if (const mpd_song* song = mpd_entity_get_song(entity))
					{
						uri = mpd_song_get_uri(song);
						if (const char* trackStr = mpd_song_get_tag(song, MPD_TAG_TRACK, 0))
							track = atoi(trackStr);
					}
					break;

				case MPD_ENTITY_TYPE_DIRECTORY:
					if (const mpd_directory* dir = mpd_entity_get_directory(entity))
						uri = mpd_directory_get_path(dir);
					break;
				}

				if (uri)
				{
					const char* name = uri;
					if (strlen(dirname))
						name += strlen(dirname) + 1;
					//printf("%s\n", uri);

					DirEntry entry;
					entry.mURIType = DirEntry::EURIType::Local;
					entry.mURI = uri;
					entry.mName = name;
					entry.mIsDir = (type == MPD_ENTITY_TYPE_DIRECTORY);
					if (track != -1)
						entry.mTrack = track;
					outDirEntries.push_back(entry);
				}

				mpd_entity_free(entity);
			}
		}

		mpd_connection_free(conn);
	}
}

void MPDDatabaseModule::Rescan(std::string& dirname)
{
	// - since our choose browses the filesystem, instead of the database
	//   we'd ideally have something which shows both, but having a scan option will suffice for now.
	// - for the same reason, there's no point having a refresh button currently
	// - you can follow the progress of a database scan with:
	//   journalctl -u mpd -f
	
	std::string cmd = "mpc update ";
	cmd.append("\"");
	cmd.append(dirname);
	cmd.append("\"");

	// work is queued in the background
	printf("%s\n", cmd.c_str());
	system(cmd.c_str());
}
