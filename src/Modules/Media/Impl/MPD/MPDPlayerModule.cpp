//
// speaker-test -t wav -c 2 -D default
// on pi5, set your default audio device to pulseaudio
// - when i wrote this originally this required: 
//     sudo raspi-config
//     advanced options -> audio config -> PulseAudio
// - now there's an option in system -> audio, i'm going to assume pulse is the default
// sudo apt-get install
//   mpd   # the daemon
//   mpc   # command line player (optional)
//   ncmpc # ncurses mpc (optional)
// sudo systemctl enable mpd
// sudo systemctl start mpd # pay attention to log (ie. run 'systemctl status mpd' and check is ok)
// note: 
//  pulseaudio runs as a user service, not a system service
//  consequently it can't see pulseaudio to be able to output to bluetooth
// accessing user services
// - systemctl --user status pulseaudio.service
// ensure you have USE_MPD as TRUE in CMakeLists.txt (it's disabled by defualt to reduce deps)
// allow mpd to use pulseaudio
// - ref https://askubuntu.com/questions/555103/mpd-with-pulseaudio
// - change /etc/mpd.conf roughly as shown
//	 the post below suggested using "127.0.0.1" instead of "localhost"
//   i ultimately went with:
//   - search "pulse"
//   - uncomment the 'audio_output {' and '}' block it sits in
//   - change the contents to something like
//      # mappy
//      type "pulse"
//      name "My PULSE Device"
//      server "127.0.0.1"
//   - (leave the remainder commented out)
// - as per https://mpd.readthedocs.io/en/stable/user.html#listeners
//   - uncomment this in /etc/mpd.conf
//     bind_to_address "/var/run/mpd/socket"
// - add the following to the end of /etc/pulse/default.pa
//     # mappy: https://askubuntu.com/questions/555103/mpd-with-pulseaudio
//	   load-module module-native-protocol-tcp auth-ip-acl=127.0.0.1
//	 then
//     systemctl --user restart pulseaudio
//   incidentally ffmpeg has similar issues, ie. this works as local user but not 'su'd as mpd
//     ffmpeg -i test.mp3 -f pulse bluez_sink.AC_80_0A_1F_54_85.a2dp_sink
// configure a samba share in the music database
// - you can cifs mount it with (obvs create /mnt/music first and ensure /mnt and /mnt/music are go+rx)
//	 sudo mkdir /mnt/music # make a mount point
//	 sudo apt-get install cifs-utils # install cifs support
//	 sudo mount -t cifs //odroid/music /mnt/music # mount remote share into /mnt/music (or: scp homeassistant:/home/mappy/mountmusic.sh ~)
//	 ln -s /mnt/music /home/mappy/Music/odroid # create a symlink in your home directory to mount point (if you didn't just set music_directory to /mnt/music)
// - in /etc/mpd.conf - change your music_directory, eg.
//		music_directory "/mnt/music"
// - likely wait on an library update
//   - mpc update
//   - journalctl -u mpd -f # we should see lots of "update: added <stuff>"
// - you can test adding with 'mpc add PATH' 'mpc status' 'mpc stop' etc (or just use ncmpc)
//
// https://www.musicpd.org/doc/libmpdclient/structmpd__connection.html
// - the mpc connection is async by default, commands are issued with 
// - mpd_send_x(conn) then block and wait for the return value of mpd_response_finish(conn)
//	 which actually flushes the command correctly
// - alternately you can use the synchronous versions mpd_run_x(conn) which will block
// examples
// - https://cpp.hotexamples.com/examples/-/-/mpd_send_stop/cpp-mpd_send_stop-function-examples.html
// 

#include "Modules/Media/Impl/MPD/MPDPlayerModule.h"

#include <mpd/connection.h>
#include <mpd/player.h>
#include <mpd/response.h>
#include <mpd/song.h>
#include <mpd/entity.h>
#include <mpd/list.h>
#include <mpd/mixer.h>
#include <mpd/queue.h>
#include <mpd/pair.h>
#include <mpd/entity.h>

REGISTER_MODULE_FACTORY(MPDPlayer, MediaPlayerModule, MPDPlayerModule);

constexpr float MaxVolume = 100.0f;

MPDPlayerModule::MPDPlayerModule(const InitParams& initParams)
	: MediaPlayerModule(initParams)
{
}

bool MPDPlayerModule::IsConnected()
{
	if (mpd_connection* conn = mpd_connection_new(NULL, 0, 0))
	{
		mpd_connection_free(conn);
		return true;	
	}

	return false;
}

void MPDPlayerModule::UpdateState()
{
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

				mState.mVolume = mpd_status_get_volume(status) / MaxVolume;
	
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
}

void MPDPlayerModule::SetPlaying(bool playing)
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

void MPDPlayerModule::TogglePause()
{
	SetPlaying(!mState.mIsPlaying);
}

void MPDPlayerModule::Prev()
{
	if (mpd_connection* conn = mpd_connection_new(NULL, 0, 0))
	{
		bool ok = false;
		if (mpd_connection_get_error(conn) == MPD_ERROR_SUCCESS)
			ok = mpd_run_previous(conn);

		if (!ok)
			fprintf(stderr, "%s\n", mpd_connection_get_error_message(conn));

		mpd_connection_free(conn);
	}
}

void MPDPlayerModule::Next()
{
	if (mpd_connection* conn = mpd_connection_new(NULL, 0, 0))
	{
		bool ok = false;
		if (mpd_connection_get_error(conn) == MPD_ERROR_SUCCESS)
			ok = mpd_run_next(conn);

		if (!ok)
			fprintf(stderr, "%s\n", mpd_connection_get_error_message(conn));

		mpd_connection_free(conn);
	}
}

void MPDPlayerModule::Stop()
{
	// TODO: test this path, check 'play' works afterwards
	if (mpd_connection* conn = mpd_connection_new(NULL, 0, 0))
	{
		bool ok = false;
		if (mpd_connection_get_error(conn) == MPD_ERROR_SUCCESS)
			ok = mpd_run_stop(conn);

		if (!ok)
			fprintf(stderr, "%s\n", mpd_connection_get_error_message(conn));

		mpd_connection_free(conn);
	}
}

void MPDPlayerModule::Seek(float value)
{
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
}

void MPDPlayerModule::SetVolume(float value)
{
	if (mpd_connection* conn = mpd_connection_new(NULL, 0, 0))
	{
		mpd_run_set_volume(conn, (int)(value * MaxVolume)); // TODO: async

		mpd_connection_free(conn);
	}

	MediaPlayerModule::SetVolume(value);
}

void MPDPlayerModule::PlayFiles(const std::vector<MediaDatabaseModule::DirEntry>& entries)
{
	if (mpd_connection* conn = mpd_connection_new(NULL, 0, 0))
	{
		// TODO: most of this doesn't need to be blocking
		mpd_run_clear(conn);

		for(const MediaDatabaseModule::DirEntry& entry : entries)
		{
			switch(entry.mURIType)
			{
			case MediaDatabaseModule::DirEntry::EURIType::Local:
				{
					const char* name = entry.mURI.c_str();
					bool ok = mpd_run_add(conn, name);
					if (!ok)
						printf("mpd: add failed %s (%s)\n", name, mpd_connection_get_error_message(conn));
				}
				break;

			default:
				printf("MPDPlayerModule::PlayFiles() unsupported mURIType %d\n", entry.mURIType);
				break;
			}
		}

		mpd_connection_free(conn);

		// bit of a hack
		SetPlaying(true);
	}
}
