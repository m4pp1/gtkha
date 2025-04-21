#include "Modules/MPVPlayer/MPVPlayerModule.h"

REGISTER_MODULE_FACTORY(MPVPlayer, MPVPlayerModule, MPVPlayerModule);

MPVPlayerModule::MPVPlayerModule(const ModuleSection& moduleConfig, TransientConfig& transientConfig)
	: Module(moduleConfig, transientConfig)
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
				printf("mpd event: [%s][%s]%s\n", data->prefix, data->level, data->text);
			}
			break;
		case MPV_EVENT_IDLE:
			printf("mpd event: idle\n");
			break;
		case MPV_EVENT_CLIENT_MESSAGE:
			{
				mpv_event_client_message* data = (mpv_event_client_message*)event->data;
				printf("mpd event: client message\n");
			}
			break;
		case MPV_EVENT_START_FILE:
			{
				// before file is loaded
				mpv_event_start_file* data = (mpv_event_start_file*)event->data;
				printf("mpd event: start file %d\n", data->playlist_entry_id);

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
				printf("mpd event: end file %d\n", data->playlist_entry_id);
			}
			break;
		case MPV_EVENT_SEEK:
			printf("mpd event: seek\n");
			break;
		case MPV_EVENT_FILE_LOADED:
			printf("mpd event: file loaded\n");
			break;
		case MPV_EVENT_PLAYBACK_RESTART:
			printf("mpd event: playback restart\n");
			break;
		case MPV_EVENT_VIDEO_RECONFIG:
			printf("mpd event: audio reconfig\n");
			break;
		case MPV_EVENT_AUDIO_RECONFIG:
			printf("mpd event: audio reconfig\n");
			break;
		default:
			printf("mpd event: event %d\n", event->event_id);
			break;
		}
	}
}

// this would make more sense in Tick, but we're transitioning
void MPVPlayerModule::PopulateMPDState(MPDModule::State& outState)
{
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
		return;
	}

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

	if (char* text; GetPropertyString("media-title", text))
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

void MPVPlayerModule::ClickButton(Button button)
{
	switch(button)
	{
	case Button::Back:
		{
			const char *cmd[] = {"playlist-prev", nullptr};
			Ok(mpv_command(mContext, cmd));
		}
		break;
	case Button::Play:
		{
			// TODO: handle stopped
			if (bool paused; GetPropertyBool("pause", paused))
			{
				paused = !paused;
				mpv_set_property(mContext, "pause", MPV_FORMAT_FLAG, &paused);
			}
		}
		break;
	case Button::Forward:
		{
			const char *cmd[] = {"playlist-next", nullptr};
			Ok(mpv_command(mContext, cmd));
		}
		break;
	}
}

void MPVPlayerModule::Seek(float value)
{
	__int64_t percent = (__int64_t)(value * 100.0f);
	Ok(mpv_set_property(mContext, "percent-pos", MPV_FORMAT_INT64, &percent));
}

// this should be part of state
// volueme is 0 to 100
float MPVPlayerModule::GetVolume()
{
	if (__int64_t value; Ok(mpv_get_property(mContext, "volume", MPV_FORMAT_INT64, &value)))
	{
		//printf("mpv volume: %d\n", (int)value);
		return (float)value / 100.0f;
	}

	return 0;
}

void MPVPlayerModule::PlayDirectory(const char* dirname)
{
	const char *cmd[] = {"loadlist", dirname, nullptr}; // default: "replace"
	if (Ok(mpv_command(mContext, cmd)))
	{
		printf("mpv play directory\n");
	}

	// inconsistent with mpd: shim a play in
	// note: wait until file is ready
	mPlayQueued = true;
}

void MPVPlayerModule::PlayFiles(const std::vector<MPDModule::DirEntry>& entries)
{
	const char* cmd[] = { "loadfile", "myfile", "replace", nullptr };
	for(const MPDModule::DirEntry& entry : entries)
	{
		// we should not be doing Subsonic url forming here :P
		char url[256];
		sprintf(url, "http://odroid:4747//rest/stream?c=gtkha&f=json&id=%s&p=admin&u=admin&v=1.8.0", entry.mID.c_str());
		cmd[1] = url;

		if (!Ok(mpv_command(mContext, cmd)))
			return;

		cmd[2] = "append";
	}
}

void MPVPlayerModule::SetVolume(float value)
{
	__int64_t volume = (__int64_t)(value * 100.0f);
	Ok(mpv_set_property(mContext, "volume", MPV_FORMAT_INT64, &volume));
}

bool MPVPlayerModule::Ok(int status, const char* param) const
{
    if (status < 0)
	{
        printf("mpv error: %s", mpv_error_string(status));
		if (param)
			printf(": %s", param);
		printf("\n");

        return false;
    }

	return true;
}

bool MPVPlayerModule::GetPropertyBool(const char* name, bool& outValue) const
{
	return Ok(mpv_get_property(mContext, name, MPV_FORMAT_FLAG, &outValue), name);
}

bool MPVPlayerModule::GetPropertyInt(const char* name, int64_t& outValue) const
{
	return Ok(mpv_get_property(mContext, name, MPV_FORMAT_INT64, &outValue), name);
}

bool MPVPlayerModule::GetPropertyString(const char* name, char*& outValue) const
{
	return Ok(mpv_get_property(mContext, name, MPV_FORMAT_STRING/*MPV_FORMAT_OSD_STRING*/, &outValue), name);
}
