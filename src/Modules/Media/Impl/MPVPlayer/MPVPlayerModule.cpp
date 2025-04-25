#include "Modules/Media/Impl/MPVPlayer/MPVPlayerModule.h"

REGISTER_MODULE_FACTORY(MPVPlayer, MediaPlayerModule, MPVPlayerModule);

MPVPlayerModule::MPVPlayerModule(const ModuleSection& moduleConfig, TransientConfig& transientConfig)
	: MediaPlayerModule(moduleConfig, transientConfig)
	, mTransientConfig(transientConfig)
{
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
	mpv_terminate_destroy(mContext);
}

void MPVPlayerModule::ReadINI()
{
	if (const char* value = mTransientConfig.ReadValue("mpv", "volume"))
		SetVolume(atof(value));
}

void MPVPlayerModule::WriteINI()
{
	char a[256];

	sprintf(a, "%f", GetVolume());
	mTransientConfig.SetValue("mpv", "volume", a);
}

bool MPVPlayerModule::IsConnected()
{
	return (mContext != nullptr); // TODO: and initialised
}

void MPVPlayerModule::Tick()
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

		char* artist = nullptr;
		char* title = nullptr;
		if (GetPropertyString("metadata/by-key/artist", artist, false) &&
			GetPropertyString("metadata/by-key/title",  title,  false))
		{
			//printf("mpv artist:%s, title:%s\n",  artist, title);
			sprintf(outState.mDetail, "%s - %s", artist, title);
		}
		else if (char* text; GetPropertyString("media-title", text))
		{
			//printf("mpv title: %s\n", text);
			strcpy(outState.mDetail, text);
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
	WriteINI(); // ideally we'd do this on destructor instead, but something needs to write out the file we change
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

bool MPVPlayerModule::GetPropertyString(const char* name, char*& outValue, const bool noisy) const
{
	return Ok(mpv_get_property(mContext, name, MPV_FORMAT_STRING/*MPV_FORMAT_OSD_STRING*/, &outValue), name, noisy);
}
