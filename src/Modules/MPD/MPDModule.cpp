//
// speaker-test -t wav -c 2 -D default
// on pi5, set your default audio device to pulseaudio
// 	sudo raspi-config
//  advanced options -> audio config -> PulseAudio
// sudo apt-get install
//   mpd   # the daemon
//   mpc   # command line player (optional)
//   ncmpc # ncurses mpc (optional)
// sudo systemctl enable mpd
// sudo systemctl start mpd # pay attention to log
// note: 
//  pulseaudio runs as a user service, not a system service
//  consequently it can't see pulseaudio to be able to output to bluetooth
// accessing user services
// - systemctl --user status pulseaudio.service
// allow mpd to use pulseaudio
// - https://askubuntu.com/questions/555103/mpd-with-pulseaudio
// - change /etc/mpd.conf exactly as shown
//	 the post below suggests using "127.0.0.1" instead of "localhost"
//   i ultimately went with:
//   - search "pulse"
//   - uncomment the block, but leave the rest commented out
//   - add the following inside
//      # mappy
//      type "pulse"
//      name "My PULSE Device"
//      server "127.0.0.1"
// - as per https://mpd.readthedocs.io/en/stable/user.html#listeners
//   - uncomment this in /etc/mpd.conf
//     bind_to_address "/var/run/mpd/socket"
// - possibly you have to wait on an library update
//   - mpc update
//   - journalctl -u mpd -f
// - change /etc/pulse/default.pa adding the following to the end
//     # mappy: https://askubuntu.com/questions/555103/mpd-with-pulseaudio
//	   load-module module-native-protocol-tcp auth-ip-acl=127.0.0.1
//	 then systemctl --user restart pulseaudio
// - incidentally ffmpeg has similar issues, ie. this works as local user but not 'su'd as mpd
//	 ffmpeg -i test.mp3 -f pulse bluez_sink.AC_80_0A_1F_54_85.a2dp_sink
// configure a samba share in the music database
// - in /etc/mpd.conf
//		music_directory "/home/mappy/Music" # actually directly into /mnt/music is simpler, and avoids having to make your home directory go+rx for 'mpd' user
// - you can cifs mount it with (obvs create /mnt/music first and ensure /mnt and /mnt/music are go+rx)
//	 sudo mkdir /mnt/music # make a mount point
//	 sudo apt-get install cifs-utils # install cifs support
//	 sudo mount -t cifs //odroid/music /mnt/music # mount remote share into /mnt/music (or: scp homeassistant:/home/mappy/mountmusic.sh ~)
//	 ln -s /mnt/music /home/mappy/Music/odroid # create a symlink in your home directory to mount point (if you didn't just set music_directory to /mnt/music)
// - you can test adding with 'mpc add PATH' 'mpc status' 'mpc stop' etc
//
// https://www.musicpd.org/doc/libmpdclient/structmpd__connection.html
// - the mpc connection is async by default, commands are issued with 
// - mpd_send_x(conn) then block and wait for the return value of mpd_response_finish(conn)
//	 which actually flushes the command correctly
// - alternately you can use the synchronous versions mpd_run_x(conn) which will block
// examples
// - https://cpp.hotexamples.com/examples/-/-/mpd_send_stop/cpp-mpd_send_stop-function-examples.html
// 

#include "Modules/MPD/MPDModule.h"
#include "Modules/MPD/Sources/MPDMain.h"
#include "Modules/MPD/Sources/MPDVolume.h"
#include "Modules/MPD/Sources/MPDChooser.h"
#include "Modules/SubsonicDB/SubsonicDBModule.h" // obviously very evil
#include "Modules/MPVPlayer/MPVPlayerModule.h"   // obviously very evil
#include "Util/Config/ModulesReader.h"
#include "Util/Config/ConfigFile.h"

#include <mpd/connection.h>
#include <mpd/player.h>
#include <mpd/response.h>
#include <mpd/song.h>
#include <mpd/entity.h>
#include <mpd/list.h>
#include <mpd/mixer.h>
#include <mpd/queue.h>
#include <mpd/pair.h>
#include <mpd/database.h>
#include <mpd/entity.h>

#include <sys/stat.h>
#include <dirent.h>

// mpd is much happier if you refer to paths from the root database folder
// rather than from the local file system path.
// you can query meta properly using this method (see below)
// and also you can queue a whole folder in one go
// removing the need for fiddly directory iteration and sorting
#define QUEUE_FOLDER

#define FORCE_MPV
#define FORCE_SUBSONIC

const float MaxVolume = 100.0f;

REGISTER_MODULE_FACTORY(MPD, MPDModule, MPDModule);

MPDModule::MPDModule(const ModuleSection& moduleConfig, TransientConfig& transientConfig)
	: Module(moduleConfig, transientConfig)
	, mTransientConfig(transientConfig)
{
	const char* rootFolder = moduleConfig.GetValue("root");
	assert(rootFolder);
	assert(strlen(rootFolder));
	mRoot = rootFolder;
	if (mRoot[mRoot.length() - 1] != '/')
		mRoot.append("/");

	ReadINI();
}

void MPDModule::ReadINI()
{
	if (const char* value = mTransientConfig.ReadValue("mpd", "folder"))
		mLastFolder = value;
}

void MPDModule::WriteINI()
{
	mTransientConfig.SetValue("mpd", "folder", mLastFolder.c_str());
}

void MPDModule::AddSources(const SecretsReader& secretsConfig, std::vector<Source*>& sources)
{
	sources.push_back(new MPDVolumeSource (secretsConfig, *this));
	sources.push_back(new MPDMainSource   (secretsConfig, *this));
	sources.push_back(new MPDChooserSource(secretsConfig, *this));
}

bool MPDModule::IsConnected() const
{
	if (mpd_connection* conn = mpd_connection_new(NULL, 0, 0))
	{
		mpd_connection_free(conn);
		return true;	
	}

	return false;
}

// https://github.com/MusicPlayerDaemon/libmpdclient/blob/master/src/example.c
void MPDModule::Tick()
{
	mState = State();
#ifdef FORCE_MPV
	if (mMPVPlayerModule)
	{
		mState.mValid = true;
		mMPVPlayerModule->PopulateMPDState(mState);
	}
#else
	if (mpd_connection* conn = mpd_connection_new(NULL, 0, 0))
	{
		// request what we need
		bool ok = false;
		if (mpd_command_list_begin(conn, true))
			if (mpd_send_status(conn))
				if (mpd_send_current_song(conn))
					if (mpd_command_list_end(conn))
						ok = true;
					else printf("mpd_command_list_end() failed\n");
				else printf("mpd_send_current_song() failed\n");
			else printf("mpd_send_status() failed\n");
		else printf("mpd_command_list_begin() failed\n");

		if (!ok)
		{
			mpd_connection_free(conn);
			return;
		}

		if (mpd_status* status = mpd_recv_status(conn))
		{
			// playback state
			{
				mpd_state state = mpd_status_get_state(status);

				mState.mValid = true;
				mState.mIsPlaying = (state == MPD_STATE_PLAY);

				mState.mTrackCur = mpd_status_get_song_pos(status);
				mState.mTrackMax = mpd_status_get_queue_length(status);

				// track pos
				mState.mTimeSecsCur = mpd_status_get_elapsed_ms(status) / 1000;
				mState.mTimeSecsMax = mpd_status_get_total_time(status);
				mState.mProgress = float(mState.mTimeSecsCur) / float(mState.mTimeSecsMax);

				// ...
				mpd_status_free(status); // seems a bit early to free this? maybe scope reasons?
			}

			// do something else...
			if (!mpd_response_next(conn))
				printf("mpd_response_next failed\n");

			// status text (sample code loops both for song and tags)
			// ...

			if (mpd_song* song = mpd_recv_song(conn))
			{
				const char* artist = nullptr;
				const char* track = nullptr;
				const char* title = nullptr;
				const char* uri = nullptr;

				//printf("mpd_recv_song() ok\n");
				artist = mpd_song_get_tag(song, MPD_TAG_ARTIST, 0);
				//track = mpd_song_get_tag(song, MPD_TAG_TRACK, 0);
				title = mpd_song_get_tag(song, MPD_TAG_TITLE, 0);
				uri = mpd_song_get_uri(song);
				//printf("uri:%s\n", uri);

				if (artist && /*track &&*/ title)
				{
					//sprintf(mState.mDetail, "%s - %s - %s", artist, track, title);
					sprintf(mState.mDetail, "%s - %s", artist, title);
				}
				else
				{
					while(const char* slash = strchr(uri, '/'))
						uri = slash + 1;

					strcpy(mState.mDetail, uri);
				}

				mpd_song_free(song);
			}
		}
		else
			printf("mpd_recv_status() failed\n");

		mpd_connection_free(conn);
	}
#endif
}

void MPDModule::ControlClicked(Control control)
{
	printf("mpd: clicked %d\n", (int)control);

#ifdef FORCE_MPV
	if (mMPVPlayerModule)
	{
		switch(control)
		{
		case Control::Back:
			mMPVPlayerModule->ClickButton(MPVPlayerModule::Button::Back);
			break;
		case Control::Play:
			mMPVPlayerModule->ClickButton(MPVPlayerModule::Button::Play);
			break;
		case Control::Forward:
			mMPVPlayerModule->ClickButton(MPVPlayerModule::Button::Forward);
			break;
		}

		mState.mValid = true;
	}
#else
	// caching a connection seems to mean we lose state if something else interacts
	// so create one each time
	if (mpd_connection* conn = mpd_connection_new(NULL, 0, 0))
	{
		if (mpd_connection_get_error(conn) != MPD_ERROR_SUCCESS)
			fprintf(stderr, "%s\n", mpd_connection_get_error_message(conn));
		else
		{
			bool ok = true;
			switch(control)
			{
			case Control::Back:
				ok = mpd_run_previous(conn);
				break;
			#ifdef SIMPLE_PLAY_STATE
			case Control::Play:
				TogglePause();
				break;
			#else				
			case Control::Play:
				ok = mpd_run_play(conn);
				break;
			case Control::Pause:
				ok = mpd_run_pause(conn, true);
				break;
			case Control::Stop:
				ok = mpd_run_stop(conn);
				break;
			#endif
			case Control::Forward:
				ok = mpd_run_next(conn);
				break;
			#ifdef NO_EJECT
			#else
			case Control::Eject:
				Browse();
				break;
			#endif
			}

			if (!ok)
				fprintf(stderr, "%s\n", mpd_connection_get_error_message(conn));
		}

		mpd_connection_free(conn);
	}
	else
		fprintf(stderr, "Out of memory\n");
#endif		
}

void MPDModule::Seek(float value)
{
#ifdef FORCE_MPV
	if (mMPVPlayerModule)
		mMPVPlayerModule->Seek(value);
#else
	if (mpd_connection* conn = mpd_connection_new(NULL, 0, 0))
	{
		if (mpd_status* status = mpd_run_status(conn))
		{
			unsigned leng = mpd_status_get_total_time(status);
			float seekSecs = value * (float)leng;
			mpd_run_seek_current(conn, seekSecs, false); // TODO: likely needn't be synchronous

			printf("seek float:%.02f = secs:%d\n", value, (int)seekSecs);

			mpd_status_free(status);
		}
		mpd_connection_free(conn);
	}
#endif
}

float MPDModule::GetVolume() const
{
	float volume = 1.0f;

#ifdef FORCE_MPV
	if (mMPVPlayerModule)
		volume = mMPVPlayerModule->GetVolume();
#else
	if (mpd_connection* conn = mpd_connection_new(NULL, 0, 0))
	{
		if (mpd_status* status = mpd_run_status(conn))
		{
			volume = mpd_status_get_volume(status) / MaxVolume; // cache scaled volume to de-dupe?
			mpd_status_free(status);
		}

		mpd_connection_free(conn);
	}
#endif

	return volume;
}

void MPDModule::SetVolume(float value)
{
#ifdef FORCE_MPV
	if (mMPVPlayerModule)
		mMPVPlayerModule->SetVolume(value);
#else
	if (mpd_connection* conn = mpd_connection_new(NULL, 0, 0))
	{
		mpd_run_set_volume(conn, (int)(value * MaxVolume)); // TODO: async

		mpd_connection_free(conn);
	}
#endif	
}

void MPDModule::SetPlaying(bool playing)
{
	// TODO: ideally this would update the MPDDevice UIState.mEnableButtonPressed
	if (mpd_connection* conn = mpd_connection_new(NULL, 0, 0))
	{
		if (playing)
			mpd_run_play(conn);
		else
			mpd_run_pause(conn, true);

		mpd_connection_free(conn);
	}
}

bool MPDModule::IsPlaying()
{
	bool isPlaying = false;

#ifdef FORCE_MPV
	if (mMPVPlayerModule)
	{
		State state;
		mMPVPlayerModule->PopulateMPDState(state);
		isPlaying = state.mIsPlaying;
	}
#else
	if (mpd_connection* conn = mpd_connection_new(NULL, 0, 0))
	{
		if (mpd_status* status = mpd_run_status(conn))
		{
			mpd_state state = mpd_status_get_state(status);

			switch(state)
			{
			case MPD_STATE_PLAY:
				isPlaying = true;
				break;
			case MPD_STATE_STOP:
			case MPD_STATE_PAUSE:
				isPlaying = false;
				break;
			}

			mpd_status_free(status);
		}

		mpd_connection_free(conn);
	}
#endif

	return isPlaying;
}

void MPDModule::TogglePause()
{
#ifdef FORCE_MPV
	if (mMPVPlayerModule)
	{
		// weird solution
		mMPVPlayerModule->ClickButton(MPVPlayerModule::Button::Play);
	}
#else
	SetPlaying(!IsPlaying());
#endif
}

#ifdef NO_EJECT
#else
void MPD::Browse()
{
	if (GtkWidget* dialog = gtk_file_chooser_dialog_new(
		"Open File",
		GTK_WINDOW(mWindow), 
		GTK_FILE_CHOOSER_ACTION_SELECT_FOLDER,
		"_Cancel", GTK_RESPONSE_CANCEL,
		"_Open", GTK_RESPONSE_OK,
		NULL))
	{
		GtkFileChooser* chooser = GTK_FILE_CHOOSER(dialog);

		if (mLastFolder.length())
			gtk_file_chooser_set_current_folder(chooser, mLastFolder.c_str());

		gint res = gtk_dialog_run(GTK_DIALOG(dialog));
		printf("mpd: tk_dialog_run() returned %d\n", res);
		if (res == GTK_RESPONSE_OK)
		{
			char* dirname = gtk_file_chooser_get_current_folder(chooser);
			printf("mpd: chose %s\n", dirname);

			PlayDirectory(dirname);
		}

		gtk_widget_destroy(dialog);
	}
}
#endif

void MPDModule::PlayDirectory(const char* dirname)
{
	#ifdef FORCE_SUBSONIC
	#else	
	if (DIR* dir = opendir(dirname))
	{
		#ifdef QUEUE_FOLDER
		#else
		const char* extPlaylist = "m3u";
		const char* extAllowList[] = 
		{
			"mp3",
			"ogg",
		};

		std::vector<std::string> files;
		std::vector<std::string> playlists;
		while(dirent* dirent = readdir(dir))
		{
			if ((dirent->d_type & DT_DIR) == 0)
			{
				const char* filename = dirent->d_name;
				const char* ext = strrchr(filename, '.');
				bool skip = true;

				if (ext++)
				{
					std::string pathedFilename = dirname + std::string("/") + std::string(filename);

					if (!strcasecmp(ext, extPlaylist))
					{
						playlists.push_back(pathedFilename);
						skip = false;
					}
					else
					{
						for(size_t i = 0; i < sizeof(extAllowList) / sizeof(extAllowList[0]); ++i)
							if (!strcasecmp(ext, extAllowList[i]))
							{
								files.push_back(pathedFilename);
								skip = false;
							}
					}
				}

				if (skip)
					printf("x %s\n", filename);
				else
					printf("- %s\n", filename);
			}
		}
		closedir(dir);

		std::sort(files.begin(), files.end());

		const char* mntMusic = "/mnt/music/";

		#if 0
		if (files.size())
		{
			// reading songs in folder, with meta example
			if (mpd_connection* conn = mpd_connection_new(NULL, 0, 0))
			{
				const char* poopDir = dirname + strlen(mntMusic);
				bool ok = mpd_send_list_meta(conn, poopDir);

				// matches CHECK_CONNECTION macro
				if (mpd_connection_get_error(conn))
				{
					printf("%s", mpd_connection_get_error_message(conn));
				}

				while(mpd_entity* entity = mpd_recv_entity(conn))
				{
					mpd_entity_type type = mpd_entity_get_type(entity);
					if (type == MPD_ENTITY_TYPE_SONG)
					{
						if (const mpd_song* song = mpd_entity_get_song(entity))
						{
							_mpd_song* _song = (_mpd_song*)song;

							const char* uri = mpd_song_get_uri(song);
							printf("%s\n", uri);

							for(int tag = 0; tag < MPD_TAG_COUNT; ++tag)
							{
								const char* data = mpd_song_get_tag(song, (mpd_tag_type)tag, 0);
								if (data)
									printf("%d: %s\n", tag, data);
							}

							const char* artist = mpd_song_get_tag(song, MPD_TAG_ARTIST, 0);
							const char* title =  mpd_song_get_tag(song, MPD_TAG_TITLE, 0);
							//mpd_song_free(song); // we can't free a const song
						}
					}
				}

				mpd_connection_free(conn);
			}
		}
		#endif

		if (playlists.size())
		{
			files.clear();
			for(const std::string& playlist : playlists)
			{
				if (FILE* fin = fopen(playlist.c_str(), "rt"))
				{
					char buf[512];
					while(fgets(buf, sizeof(buf), fin))
					{
						if (strlen(buf) && buf[0] != '#')
						{
							// some of my m3u files have line termination \0\r\n
							for(char* c = buf + strlen(buf) - 1; c > buf; --c)
							{
								if (*c != '\r' && *c != '\n')
									break;
								*c = 0;
							}

							std::string pathedFilename = dirname + std::string("/") + std::string(buf);
							files.push_back(pathedFilename);
						}
					}
					fclose(fin);
				}
			}
		}
		#endif

		#ifdef FORCE_MPV
		if (mMPVPlayerModule)
		{
			mMPVPlayerModule->PlayDirectory(dirname);

			mLastFolder = dirname;
			WriteINI();
		}
		#else
		if (mpd_connection* conn = mpd_connection_new(NULL, 0, 0))
		{
			// TODO: most of this doesn't need to be blocking
			mpd_run_clear(conn);

			#ifdef QUEUE_FOLDER
			char plap[512];
			strcpy(plap, dirname + mRoot.length());
			bool ok = mpd_run_add(conn, plap);
			if (!ok)
				printf("mpd: add folder failed %s (%s)\n", plap, mpd_connection_get_error_message(conn));
			#else
			for(const std::string file : files)
			{
				bool ok = mpd_run_add(conn, file.c_str());
				if (!ok)
					printf("mpd: add failed %s (%s)\n", file.c_str(), mpd_connection_get_error_message(conn));
			}
			#endif

			mLastFolder = dirname;

			#if 0 // sanity check that cwd hasn't changed
			char cwd[512];
			getcwd(cwd, sizeof(cwd));
			printf("cwd:%s\n", cwd);
			#endif

			WriteINI();

			SetPlaying(true);

			mpd_connection_free(conn);
		}
		#endif
	}
	else
		printf("mpd: opendir() failed\n");
	#endif
}

// PlayDirectory() iterating the filesystem seems kinda pointless, we already gathered a list of files
// they've also been sorted by the chooser
void MPDModule::PlayFiles(const std::vector<DirEntry>& entries)
{
	#ifdef FORCE_SUBSONIC
	mMPVPlayerModule->PlayFiles(entries);
	#endif
}

// taken from commented out code in PlayDirectory()
void MPDModule::ReadDirectory(const std::string& path, std::vector<DirEntry>& outDirEntries)
{
	const char* dirname = path.c_str();
	// skip the root, except the trailing slash
	dirname += mRoot.length() - 1;
	// if there is a trailing slash (we're not in the root), skip it
	if (*dirname == '/')
		dirname++;

#ifdef FORCE_SUBSONIC // obviously very evil
	if (mSubsonicDBModule)
	{
		std::vector<SubsonicDBModule::Item> items;
		if (mSubsonicDBModule->ReadDirectory(dirname, items))
		{
			for (const SubsonicDBModule::Item& item : items)
			{
				DirEntry entry;
				entry.mName = item.mPath;
				entry.mIsDir = (item.mType == SubsonicDBModule::Item::EType::Folder);
				entry.mTrack = item.mTrack;
				entry.mID =    item.mID;
				outDirEntries.push_back(entry);
			}
		}
	}
#else		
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
					if (strlen(dirname))
						uri += strlen(dirname) + 1;
					//printf("%s\n", uri);

					DirEntry entry;
					entry.mName = uri;
					entry.mIsDir = (type == MPD_ENTITY_TYPE_DIRECTORY);
					if (track != -1)
						entry.mTrack = track;
					outDirEntries.push_back(entry);
				}
			}
		}

		mpd_connection_free(conn);
	}
#endif	
}
