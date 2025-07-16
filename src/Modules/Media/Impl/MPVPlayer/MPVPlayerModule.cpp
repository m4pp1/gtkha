#include "Modules/Media/Impl/MPVPlayer/MPVPlayerModule.h"
#include "Device/Refresh.h"

REGISTER_MODULE_FACTORY(MPVPlayer, MediaPlayerModule, MPVPlayerModule);

MPVPlayerModule::MPVPlayerModule(const ModuleSection& moduleConfig, TransientConfig& transientConfig, const SecretsReader& secretsConfig)
	: MediaPlayerModule(moduleConfig, transientConfig, secretsConfig)
	, mTransientConfig(transientConfig)
{
	RegisterForTick(RefreshHandler::Static_Get()); // fixme: should be passed RefreshHandler, then we don't need the include Refresh.h either

	unsigned long version = mpv_client_api_version();
	int major = (version << 16);
	int minor = (version & 0xffff);

	mContext = mpv_create();
	if (!mContext)
		return;

#if 1 // disable external window
	const char* no = "no";
	if (!Ok(mpv_set_option(mContext, "audio-display", MPV_FORMAT_STRING, &no)))
		return;
	if (!Ok(mpv_set_option(mContext, "video", MPV_FORMAT_STRING, &no)))
		return;
	if (!Ok(mpv_set_option(mContext, "terminal", MPV_FORMAT_STRING, &no)))
		return;
#else // do various mad things to external window. for any to work, we must queue on startup
	const char* yes = "yes";
	if (!Ok(mpv_set_option(mContext, "idle", MPV_FORMAT_STRING, &yes)))
		return;

	if (!Ok(mpv_set_option(mContext, "osc", MPV_FORMAT_STRING, &yes)))
		return;

	const char* level = "3";
	if (!Ok(mpv_set_option(mContext, "osd-level", MPV_FORMAT_STRING, &level)))
		return;

	const char* scale = "0.5";
	if (!Ok(mpv_set_option(mContext, "window-scale", MPV_FORMAT_STRING, &scale)))
		return;

	// doesn't help
	if (!Ok(mpv_set_option(mContext, "keep-open", MPV_FORMAT_STRING, &yes)))
		return;
#endif		

	if (!Ok(mpv_initialize(mContext)))
		return;

	ReadINI();

#if 0
	{
		const char* song = "/mnt/music/bandcamp/4mat/Modern Closure (2019)/";
		const char *cmd[] = {"loadlist", song, nullptr}; // default: "replace"
		if (!Ok(mpv_command(mContext, cmd)))
			return;
	}
#elif 0
	{
		const char* song = "/mnt/music/bandcamp/4mat/Modern Closure (2019)/4mat - Modern Closure - 01 A sunken moon.mp3";
		const char *cmd[] = {"loadfile", song, nullptr}; // default: "replace"
		if (!Ok(mpv_command(mContext, cmd)))
			return;
	}

	{
		const char* song = "/mnt/music/bandcamp/4mat/Modern Closure (2019)/4mat - Modern Closure - 02 Washed Up.mp3";
		const char *cmd[] = {"loadfile", song, "append", nullptr};
		if (!Ok(mpv_command(mContext, cmd)))
			return;
	}
#elif 0
	{
		const char* song = "http://odroid:4747//rest/stream?c=gtkha&f=json&id=tr-18749&p=admin&u=admin&v=1.8.0";
		const char *cmd[] = {"loadfile", song, nullptr}; // default: "replace"
		if (!Ok(mpv_command(mContext, cmd)))
			return;
	}
#endif
}

MPVPlayerModule::~MPVPlayerModule()
{
	WriteINI();

	mpv_terminate_destroy(mContext);
}

void MPVPlayerModule::ReadINI()
{
	if (const char* value = mTransientConfig.ReadValue("mpv", "volume"))
		SetVolume(atof(value));

	__int64_t playlistPos, playlistMax;

	if (const char* value = mTransientConfig.ReadValue("mpv", "playlist-pos"))
		playlistPos = atoi(value);
	else
		return;

	if (const char* value = mTransientConfig.ReadValue("mpv", "playlist-count"))
		playlistMax = atoi(value);
	else
		return;

	const char* cmd[] = { "loadfile", "myfile", "append", nullptr };

	for(int i = 0; i < playlistMax; ++i)
	{
		char a[256];
		sprintf(a, "playlist-file%d", i);

		if (const char* value = mTransientConfig.ReadValue("mpv", a))
		{
			cmd[1] = value;
			//cmd[2] = (i == playlistPos) ? "append-play" : "append";

			if (!Ok(mpv_command(mContext, cmd)))
				return;
		}
		else
			return;
	}

	// queue some stuff for once we've started up and have hopefully completed some loading
	mSetPlaylistPosQueued = playlistPos;
	
	if (const char* value = mTransientConfig.ReadValue("mpv", "playlist-time"))
		mSetTimePosQueued = atol(value);

	printf("MPVPlayerModule::ReadINI(): completed without errors\n");
}

void MPVPlayerModule::WriteINI()
{
	char a[256];

	// volume
	sprintf(a, "%f", GetVolume());
	mTransientConfig.SetValue("mpv", "volume", a);

	// playlist
	mTransientConfig.RemoveKeysBeginning("mpv", "playlist");

	__int64_t playlistPos, playlistMax;
	if (!GetPropertyInt("playlist-pos", playlistPos))
		return;

	if (!GetPropertyInt("playlist-count", playlistMax))
		return;

	std::vector<std::string> playlist;
	for(int i = 0; i < playlistMax; ++i)
	{
		char prop[64];
		sprintf(prop, "playlist/%d/filename", i);
		
		std::string value;
		if (!GetPropertyString(prop, value))
			return;

		playlist.push_back(value);
	}

	sprintf(a, "%d", playlistPos);
	mTransientConfig.SetValue("mpv", "playlist-pos", a);

	sprintf(a, "%d", playlistMax);
	mTransientConfig.SetValue("mpv", "playlist-count", a);

	int index = 0;
	for(const std::string& filename : playlist)
	{
		sprintf(a, "playlist-file%d", index);
		mTransientConfig.SetValue("mpv", a, playlist[index].c_str());

		++index;
	}

	if (__int64_t seconds; GetPropertyInt("time-pos", seconds))
	{
		sprintf(a, "%d", (int)seconds);
		mTransientConfig.SetValue("mpv", "playlist-time", a);
	}
}

bool MPVPlayerModule::IsConnected()
{
	return (mContext != nullptr); // TODO: and initialised
}

void MPVPlayerModule::Main_Tick()
{
	while(true)
	{
		mpv_event* event = mpv_wait_event(mContext, 0);

		if (event->event_id == MPV_EVENT_NONE)
			break;

		switch(event->event_id)
		{
		case MPV_EVENT_LOG_MESSAGE:
			{
				mpv_event_log_message* data = (mpv_event_log_message*)event->data;
				printf("mpv event: [%s][%s]%s\n", data->prefix, data->level, data->text);
			}
			break;
		case MPV_EVENT_IDLE:
			printf("mpv event: idle\n");
			break;
		case MPV_EVENT_CLIENT_MESSAGE:
			{
				mpv_event_client_message* data = (mpv_event_client_message*)event->data;
				printf("mpv event: client message\n");
			}
			break;
		case MPV_EVENT_START_FILE:
			{
				// before file is loaded
				mpv_event_start_file* data = (mpv_event_start_file*)event->data;
				printf("mpv event: start file %d\n", data->playlist_entry_id);

				if (mPlayQueued)
				{
					if (bool paused; GetPropertyBool("pause", paused))
					{
						paused = false;
						Ok(mpv_set_property(mContext, "pause", MPV_FORMAT_FLAG, &paused));
					}

					mPlayQueued = false;
				}
			}
			break;
		case MPV_EVENT_END_FILE:
			{
				mpv_event_end_file* data = (mpv_event_end_file*)event->data;
				printf("mpv event: end file %d\n", data->playlist_entry_id);
			}
			break;
		case MPV_EVENT_SEEK:
			printf("mpv event: seek\n");
			break;
		case MPV_EVENT_FILE_LOADED:
			printf("mpv event: file loaded\n");
			break;
		case MPV_EVENT_PLAYBACK_RESTART:
			printf("mpv event: playback restart\n");
			break;
		case MPV_EVENT_VIDEO_RECONFIG:
			printf("mpv event: audio reconfig\n");
			break;
		case MPV_EVENT_AUDIO_RECONFIG:
			printf("mpv event: audio reconfig\n");
			break;
		default:
			printf("mpv event: event %d\n", event->event_id);
			break;
		}
	}

	// probalby ideally we'd wait for MPV_EVENT_START_FILE or similar
	if (mSetPlaylistPosQueued != -1)
	{
		if (!Ok(mpv_set_property(mContext, "playlist-pos", MPV_FORMAT_INT64, &mSetPlaylistPosQueued), "playlist-pos"))
			return;

		mSetPlaylistPosQueued = -1;
	}
	else if (mSetTimePosQueued != -1)
	{
		if (!Ok(mpv_set_property(mContext, "time-pos", MPV_FORMAT_INT64, &mSetTimePosQueued), "time-pos"))
			return;

		SetPlaying(false);

		mSetTimePosQueued = -1;
	}
}

void MPVPlayerModule::UpdateState()
{
	State outState;
	outState.mValid = true;

	if (__int64_t value; Ok(mpv_get_property(mContext, "volume", MPV_FORMAT_INT64, &value)))
	{
		//printf("mpv volume: %d\n", (int)value);
		outState.mVolume = (float)value / 100.0f;
	}

	if (__int64_t value; GetPropertyInt("playlist-pos", value))
	{
		//printf("mpv playlist-pos: %d\n", (int)value);
		outState.mTrackCur = value;
	}

	if (__int64_t value; GetPropertyInt("playlist-count", value))
	{
		//printf("mpv playlist-count: %d\n", (int)value);
		outState.mTrackMax = value;
	}

	// Returns yes/true if no file is loaded, but the player is staying around because of the --idle option.
	if (int idle; Ok(mpv_get_property(mContext, "idle-active", MPV_FORMAT_FLAG, &idle)) && idle)
	{
		// we can't read several things while 'idle'
	}
	else
	{
		if (bool paused; GetPropertyBool("pause", paused))
		{
			//printf("mpv paused: %d\n", paused);
			outState.mIsPlaying = !paused;
		}

		// note: while we're waiting for the load the next 3 properties will fail
		// tbh the title is likely to be the filename too
		if (__int64_t seconds; GetPropertyInt("time-pos", seconds))
		{
			//printf("mpv time-pos: %d\n", (int)seconds);
			outState.mTimeSecsCur = seconds;
		}

		if (__int64_t value; GetPropertyInt("duration", value))
		{
			//printf("mpv duration: %d\n", (int)value);
			outState.mTimeSecsMax = value;
		}

		if (__int64_t percent; GetPropertyInt("percent-pos", percent))
		{
			//printf("mpv time: %d\n", (int)percent);
			outState.mProgress = (float)percent / 100.0f;
		}

		std::string artist;
		std::string title;
		if (GetPropertyString("metadata/by-key/artist", artist, false) &&
			GetPropertyString("metadata/by-key/title",  title,  false))
		{
			//printf("mpv artist:%s, title:%s\n",  artist, title);
			sprintf(outState.mDetail, "%s - %s", artist.c_str(), title.c_str());
		}
		else if (std::string text; GetPropertyString("media-title", text))
		{
			//printf("mpv title: %s\n", text);
			strcpy(outState.mDetail, text.c_str());
		}

		// for streaming: 
		// - media-title just gives the url (even with MPV_FORMAT_OSD_STRING)
		// - we get 0 here
		if (__int64_t count; GetPropertyInt("metadata/list/count", count))
		{
			//printf("mpv meta count: %d\n", count);
		}
	}

	mState = outState;
}

void MPVPlayerModule::SetPlaying(bool playing)
{
	// TODO: handle stopped
	int paused = !playing;
	Ok(mpv_set_property(mContext, "pause", MPV_FORMAT_FLAG, &paused));
}

void MPVPlayerModule::TogglePause()
{
	if (bool paused; GetPropertyBool("pause", paused))
	{
		SetPlaying(paused);
	}
}

void MPVPlayerModule::Prev()
{
	const char *cmd[] = {"playlist-prev", nullptr};
	Ok(mpv_command(mContext, cmd));
}

void MPVPlayerModule::Next()
{
	const char *cmd[] = {"playlist-next", nullptr};
	Ok(mpv_command(mContext, cmd));
}


void MPVPlayerModule::Seek(float value)
{
	__int64_t percent = (__int64_t)(value * 100.0f);
	Ok(mpv_set_property(mContext, "percent-pos", MPV_FORMAT_INT64, &percent));
}

void MPVPlayerModule::PlayFiles(const std::vector<MediaDatabaseModule::DirEntry>& entries)
{
	const char* cmd[] = { "loadfile", "myfile", "replace", nullptr };
	for(const MediaDatabaseModule::DirEntry& entry : entries)
	{
		switch(entry.mURIType)
		{
		case MediaDatabaseModule::DirEntry::EURIType::Local:
		case MediaDatabaseModule::DirEntry::EURIType::StreamURI:
			{
				cmd[1] = entry.mURI.c_str();

				if (!Ok(mpv_command(mContext, cmd)))
					return;
		
				cmd[2] = "append";
			}
			break;

		default:
			printf("MPVPlayerModule::PlayFiles() unsupported mURIType %d\n", entry.mURIType);
			break;
		}
	}

	// inconsistent with mpd: shim a play in
	// note: wait until file is ready
	mPlayQueued = true;
}

void MPVPlayerModule::SetVolume(float value)
{
	__int64_t volume = (__int64_t)(value * 100.0f);
	Ok(mpv_set_property(mContext, "volume", MPV_FORMAT_INT64, &volume));
#if 0 // removing this to avoid us writing during startup
	WriteINI(); // ideally we'd do this on destructor instead, but something needs to write out the file we change
#endif
}

bool MPVPlayerModule::Ok(int status, const char* param, const bool noisy) const
{
    if (status < 0)
	{
		if (noisy)
		{
			printf("mpv error: %s", mpv_error_string(status));
			if (param)
				printf(": %s", param);
			printf("\n");
		}

        return false;
    }

	return true;
}

bool MPVPlayerModule::GetPropertyBool(const char* name, bool& outValue, const bool noisy) const
{
	return Ok(mpv_get_property(mContext, name, MPV_FORMAT_FLAG, &outValue), name, noisy);
}

bool MPVPlayerModule::GetPropertyInt(const char* name, int64_t& outValue, const bool noisy) const
{
	return Ok(mpv_get_property(mContext, name, MPV_FORMAT_INT64, &outValue), name, noisy);
}

bool MPVPlayerModule::GetPropertyString(const char* name, std::string& outValue, const bool noisy) const
{
	if (char* ret; Ok(mpv_get_property(mContext, name, MPV_FORMAT_STRING/*MPV_FORMAT_OSD_STRING*/, &ret), name, noisy))
	{
		outValue = ret;
		mpv_free(ret);

		return true;
	}
	
	return false;
}
