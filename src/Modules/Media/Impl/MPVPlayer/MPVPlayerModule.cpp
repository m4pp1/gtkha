#include "Modules/Media/Impl/MPVPlayer/MPVPlayerModule.h"
#include "Modules/Media/Sources/MediaHost.h"
#include "Layout/Layout.h"
#include "Util/Config/ConfigFile.h"
#include "Util/Defines.h"
#include "Util/Log.h"

REGISTER_MODULE_FACTORY(MPVPlayer, MediaPlayerModule, MPVPlayerModule);

constexpr bool NoisyMPV = false; // possibly change the debug level too
constexpr bool UseVideo = true;

MPVPlayerModule* MPVPlayerModule::gThis = nullptr;

MPVPlayerModule::MPVPlayerModule(const InitParams& initParams)
	: MediaPlayerModule(initParams)
	, mTransientConfig(initParams.mTransientConfig)
{
	gThis = this;

	Defines::Register("MPV_VIDEO", UseVideo);

	initParams.mModuleConfig.GetBool("reload_playlist", mReloadPlaylist);

	// default to gpu, but can override
	// to get a list of supported VOs run mpv standalone with
	// --vo=help
	mVO = "gpu";
	if (const char* vo = initParams.mModuleConfig.GetValue("vo"))
		mVO = vo;

	RegisterForTick(initParams.mRefreshHandler);

	unsigned long version = mpv_client_api_version();
	int major = (version << 16);
	int minor = (version & 0xffff);

	mContext = mpv_create();
	if (!mContext)
	{
		assertm(false, "mpv_create() failed"); // other code will break and i'd rather know this failed
		return;
	}

	if (NoisyMPV)
	{
		#if 0 // log to terminal
		SetPropertyString("terminal", "yes");

		// log level: https://mpv.io/manual/stable/#terminal
		if (!SetPropertyString("msg-level", "all=v"))
			printf("mpv: failed setting log level\n");
		#elif 1 // log via events
		mpv_request_log_messages(mContext, "v"); // (from .h) Valid log levels: no fatal error warn info v debug trace
		#endif
	}
	else
		mpv_request_log_messages(mContext, "warn");

	if (UseVideo == false)
	{
		// disable external window

		if (!SetPropertyString("audio-display", "no"))
			return;

		EnableVideo(false);

		if (!SetPropertyString("terminal", "no"))
			return;
	}
	else
	{
		// do various mad things to external window. for any to work, we must queue on startup

		// idle instead of quitting on stop
		if (!SetPropertyString("idle", "yes"))
			return;

		// load on-screen-controller
		SetPropertyString("osc", "yes");

		// 0:disabled, 1:enabled-triggers on action, 2:enabled+current time 3:enabled+--osf-status-msg
		SetPropertyString("osd-level", "3");

		// reduce scale, strictly this is redundant as the window should be sized via embedding or rc.xml
		SetPropertyString("window-scale", "0.5");

		// doesn't help
		SetPropertyString("keep-open", "yes");

		// force gpu render?
		// and hwdec?
		SetPropertyString("vo", mVO.c_str());

		// by default mpv inhibits the screensaver during playback
		// i'd rather manage that myself
		SetPropertyString("stop-screensaver", "no");
	}

	// for flexibility: allow multiple sections, with multiple keys
	for(const ConfigFileSection& section : initParams.mModuleReader.GetSections())
		if (section.m_name == "mpv.pairs")
		{
			for(const ConfigFileKeyValue& pair : section.m_keys)
			{
				const char* key = pair.m_key.c_str();
				const char* value = pair.m_value.c_str();

				SetPropertyString(key, value);
			}
		}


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

void MPVPlayerModule::InitMainWindow(const InitMainWindowState& initMainWindowState)
{
	if (UseVideo)
	{
		printf("MPVPlayerModule::InitMainWindow\n");

		#if 0
		EnableVideo(true);
		mPlayingVideo = true;
		{
			const char* song = "/mnt/music/_new_mess/Dave_Skywalker_Bonus_Digital_Content/Videos/One Night in Nottingham.mp4";
			//const char* song = "https://www.youtube.com/watch?v=UBrKISF1H_0";
			//const char* song = "https://www.twitch.tv/riotgames";
			//const char* song = "https://www.twitch.tv/videos/2592666821";

			const char *cmd[] = {"loadfile", song, nullptr}; // default: "replace"
			if (!Ok(mpv_command(mContext, cmd)))
				return;
		}
		#endif

		// set a title we can recognise in ~/.config/labwc/rc.xml
		// - force the window size (as there doesn't seem to be any other way of doing this. mpd docs say it is hampered by wayland) 
		// - force on-top, see https://labwc.github.io/labwc-actions.5.html
		// additional
		// - my local version of this file had most of it one line and needed line splitting. i put my stuff in the middle, see below
		// - config can be reloaded with "labwc --reconfigure". if running from a remote shell, use "LABWC_PID=x labwc --reconfigure" where x was pid on local shell
		// - i'd like to mention --reconfigure in the xml but it breaks xml comment rules :P
		// my file:
		/* 
			<openbox_config xmlns="http://openbox.org/3.4/rc">
				...
				<windowRules>
					<windowRule title="gtkha mpv">
						<action name="MoveTo" x="193" y="62" />
						<action name="ResizeTo" width="607" height="326" />
						<action name="ToggleAlwaysOnTop" />
					</windowRule>
				</windowRules>
			</openbox_config>
		*/
		SetPropertyString("title", "gtkha mpv");

		#if 0 // it can be forced on top, but not via these means, you can select from the windows alt-space menu
		      // https://www.reddit.com/r/mpv/comments/ribu6d/some_way_to_make_mpv_be_always_on_top_when/
		SetPropertyBool(ontop, true);
		#endif

		#if 0 // none of these work. i'd expect size to be tricky because wayland, but both fail
		if (!SetPropertyString("geometry", "80x60"))
			return;
		if (!SetPropertyString("geometry", "0:0"))
			return;
		#endif

		#if 1
		// prevent window size being messed with (when we change video stream)
		// - my chromebook currently doesn't have this
		SetPropertyBool("auto-window-resize", false);

		// aspect of window will be ignored, will insert black bars as required
		SetPropertyBool("keepaspect-window", false);

		// remove the border (critically: the title, which would bloat the window beyond what we specify in rc.xml)
		SetPropertyBool("border", false);
		#endif

		mStackLayoutNode = (StackContainerLayoutNode*)Layout_Search("stack");
		mStackLayoutNode->RegisterPageChangedCallback(this);
		mMediahostLayoutNode = (MediaHostUILayoutNode*)Layout_Search("mediahost");
		printf("%p, %p\n", mStackLayoutNode, mMediahostLayoutNode);
	}

	Exec::RegisterBang("mpv_play", Bang_PlayFile);
}

void MPVPlayerModule::EnableVideo(const bool enable)
{
	const char* flag = enable ? "auto" : "no";
	if (!SetPropertyString("video", flag))
		return;
	printf("MPVPlayerModule::EnableVideo(%d)\n", enable);
}


void MPVPlayerModule::Bang_PlayFile(const char* args)
{
	// start playback
	{
		const char *cmd[] = {"loadfile", args, nullptr}; // default: "replace"
		if (!Ok(mpv_command(mContext, cmd)))
			return;
	}

	// once we've started a video, show the window
	{
		EnableVideo(true);
		mPlayingVideo = true;
	}

	// per PlayFiles()
	mPlayQueued = true;
}

void MPVPlayerModule::ReadINI()
{
	if (const char* value = mTransientConfig.ReadValue("mpv", "volume"))
		SetVolume(atof(value));

	if (mReloadPlaylist)
	{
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

		// presumptuously assume this isn't video: and kill the window
		// - tbh this may be wrong
		// - but the window we need to dock mpv into literally isn't created by gtk
		//   until we switch to that tab
		// by having the code here, rather than in tick, we ensure that even if playlist pos is -1 we will hide the window
		EnableVideo(false);

		// queue some stuff for once we've started up and have hopefully completed some loading
		mSetPlaylistPosQueued = playlistPos;
		
		if (const char* value = mTransientConfig.ReadValue("mpv", "playlist-time"))
			mSetTimePosQueued = atol(value);
	}
	else
		printf("MPVPlayerModule::ReadINI(): mReadloadPlaylist=0\n");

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

void MPVPlayerModule::Main_Tick(float dt)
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
				if (data->log_level <= MPV_LOG_LEVEL_WARN)
					warn("mpv event: log [%s][%s]%s", data->prefix, data->level, data->text);
				else if (NoisyMPV) 
					printf("mpv event: log [%s][%s]%s", data->prefix, data->level, data->text);
			}
			break;
		case MPV_EVENT_IDLE:
			if (NoisyMPV) printf("mpv event: idle\n");
			break;
		case MPV_EVENT_CLIENT_MESSAGE:
			{
				mpv_event_client_message* data = (mpv_event_client_message*)event->data;
				if (NoisyMPV) printf("mpv event: client message\n");
			}
			break;
		case MPV_EVENT_START_FILE:
			{
				// before file is loaded
				mpv_event_start_file* data = (mpv_event_start_file*)event->data;
				if (NoisyMPV) printf("mpv event: start file %d\n", data->playlist_entry_id);
			}
			break;
		case MPV_EVENT_END_FILE:
			{
				mpv_event_end_file* data = (mpv_event_end_file*)event->data;
				if (NoisyMPV) printf("mpv event: end file %d\n", data->playlist_entry_id);
			}
			break;
		case MPV_EVENT_SEEK:
			if (NoisyMPV) printf("mpv event: seek\n");
			break;
		case MPV_EVENT_FILE_LOADED:
			if (NoisyMPV) printf("mpv event: file loaded\n");
			break;
		case MPV_EVENT_PLAYBACK_RESTART:
			if (NoisyMPV) printf("mpv event: playback restart\n");

			if (mPlayQueued)
			{
				if (bool paused; GetPropertyBool("pause", paused) && paused)
				{
					paused = false;
					SetPropertyBool("pause", paused);
				}

				mPlayQueued = false;
			}

			{
				// there will be some reconfiguring *after* this point, 
				// visible if we enable the logs,
				// but this should give the gist
				std::string vo, gpucontext("-"), ao;
				GetPropertyString("current-vo", vo);
				if (vo == "gpu")
					GetPropertyString("current-gpu-context", gpucontext);
				GetPropertyString("current-ao", ao);
				printf("mpv: vo=%s gpu-context=%s ao=%s\n", 
					vo.c_str(), gpucontext.c_str(), ao.c_str());
			}

			break;
		case MPV_EVENT_VIDEO_RECONFIG:
			if (NoisyMPV) printf("mpv event: video reconfig\n");
			break;
		case MPV_EVENT_AUDIO_RECONFIG:
			if (NoisyMPV) printf("mpv event: audio reconfig\n");
			break;
		default:
			if (NoisyMPV) printf("mpv event: event %d\n", event->event_id);
			break;
		}
	}

	// probably ideally we'd wait for MPV_EVENT_START_FILE or similar
	if (mSetPlaylistPosQueued != -1)
	{
		printf("queue: trying to set playlist-pos\n");

		if (!SetPropertyInt("playlist-pos", mSetPlaylistPosQueued))
			return;

		mSetPlaylistPosQueued = -1;
	}
	else if (mSetTimePosQueued != -1)
	{
		// log something as various situations will get us stuck here 
		// and we're re-setting a lot of state which could cause side-issues
		printf("queue: trying to set time-pos\n");

		// a track was in progress when we quit
		// - we'd like to restore the seek position
		// - but not blast out audio

		// even though we've probably just set playlist-pos
		// trying to set time-pos will fail, as will clearing pause, because
		// - no track is currently playing
		// - we're in "idle-active" mode
		// we instead need to jump through some hoops

		// - mute
		SetPropertyBool("mute", true);

		// - first confirm we are idle-active. this should only happen the first time we get here
		if (bool idleActive = false; Ok(GetPropertyBool("idle-active", idleActive)) && idleActive)
		{
			// start playback
			const char *cmd[] = {"playlist-play-index", "current", nullptr};
			Ok(mpv_command(mContext, cmd));

			// since playback doesn't start immediately, we won't be able to set time-pos
			// so we'll continue next frame (when we should no longer be idle-active)
			return;
		}

		// - set the time
		if (!SetPropertyInt("time-pos", mSetTimePosQueued))
		{
			printf("failed to set time-pos for unknown reason\n");
			return;
		}

		// - pause
		SetPlaying(false);

		// - unmute
		SetPropertyBool("mute", false);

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
		outState.mVolume = (float)value / 100.0f / mDuckMul;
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
	printf("SetPlaying(%d)\n", playing);

	if (playing)
	{
		// if stopped: restart from start of playlist
		__int64_t playlistPos;
		if (GetPropertyInt("playlist-pos", playlistPos) && playlistPos == -1)
		{
			playlistPos = 0;
			SetPropertyInt("playlist-pos", playlistPos);

			return;
		}

		// if idle-active (search elsewhere for meaning)
		bool idleActive = false;
		if (Ok(GetPropertyBool("idle-active", idleActive)) && idleActive)
		{
			const char *cmd[] = {"playlist-play-index", "current", nullptr};
			Ok(mpv_command(mContext, cmd));

			// don't "return": we still need to unpause
		}
	}

	int paused = !playing;
	Ok(mpv_set_property(mContext, "pause", MPV_FORMAT_FLAG, &paused));
}

void MPVPlayerModule::TogglePause()
{
	if (bool paused; GetPropertyBool("pause", paused))
	{
		// detect 'stopped':
		// - if we are stopped, paused==false so we set playing(false) which would do nothing
		// - so instead, consider stopped also to be paused, so we'll set playing
		if (__int64_t playlistPos; GetPropertyInt("playlist-pos", playlistPos) && playlistPos == -1)
			paused = true;
		// another stopped case
		if (bool idleActive = false; Ok(GetPropertyBool("idle-active", idleActive)) && idleActive)
			paused = true;

		SetPlaying(paused);

		paused = !paused; // we've just called SetPlaying() with it, so we've flipped it

		#if 0 // debug: toggle minimized state with pause (bug: it doesn't restore)
		printf("minimized=%d\n", paused);
		int pausedInt = (paused != 0);
		if (!Ok(mpv_set_option(mContext, "window-minimized", MPV_FORMAT_FLAG, &pausedInt)))
			return;
		#endif

		#if 0 // debug: reduce scale with pause (bug: 1% is still visible, but worse 50% or 100% stomp on the sizing configured in ~/.config/labwc/rc.xml)
		this kinda works, but 100% is not actually desirable
		const char* scale = paused ? "1%" : "50%";
		printf("setting scale: %s\n", scale);
		if (!Ok(mpv_set_option(mContext, "geometry", MPV_FORMAT_STRING, &scale)))
			return;
		#endif

		#if 0
		EnableVideo(!paused);
		#endif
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

void MPVPlayerModule::Stop()
{
	const char *cmd[] = {"stop", "keep-playlist", nullptr};
	Ok(mpv_command(mContext, cmd));
}

void MPVPlayerModule::Seek(float value)
{
	__int64_t percent = (__int64_t)(value * 100.0f);
	Ok(mpv_set_property(mContext, "percent-pos", MPV_FORMAT_INT64, &percent));
}

void MPVPlayerModule::PlayFiles(const std::vector<MediaDatabaseModule::DirEntry>& entries)
{
	EnableVideo(false);
	mPlayingVideo = false;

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

		if (entry.mIsVideo)
		{
			// per Bang_PlayFile()
			EnableVideo(true);
			mPlayingVideo = true;
		}
	}

	// inconsistent with mpd: shim a play in
	// note: wait until file is ready
	mPlayQueued = true;
}

void MPVPlayerModule::SetVolume(float value)
{
	__int64_t volume = (__int64_t)(value * mDuckMul * 100.0f);
	Ok(mpv_set_property(mContext, "volume", MPV_FORMAT_INT64, &volume));
#if 0 // removing this to avoid us writing during startup
	WriteINI(); // ideally we'd do this on destructor instead, but something needs to write out the file we change
#endif

	MediaPlayerModule::SetVolume(value);
}

bool MPVPlayerModule::Ok(int status, const char* param, const bool noisy) const
{
    if (status < 0)
	{
		if (noisy && NoisyMPV)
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
	int temp;
	if (Ok(mpv_get_property(mContext, name, MPV_FORMAT_FLAG, &temp), name, noisy))
	{
		outValue = (temp != 0);
		return true;
	}

	return false;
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

bool MPVPlayerModule::SetPropertyBool(const char* name, bool value, const bool noisy) const
{
	int ivalue = (value) ? 1 : 0;
	return Ok(mpv_set_property(mContext, name, MPV_FORMAT_FLAG, &ivalue), name, noisy);
}

bool MPVPlayerModule::SetPropertyInt(const char* name, __int64_t value, const bool noisy) const
{
	return Ok(mpv_set_property(mContext, name, MPV_FORMAT_INT64, &value), name, noisy);
}

bool MPVPlayerModule::SetPropertyString(const char* name, const char* value, const bool noisy) const
{
	// it's odd, but it does actually want the address of the string pointer, not hte string pointer
	return Ok(mpv_set_property(mContext, name, MPV_FORMAT_STRING, &value), name, noisy);
}

void MPVPlayerModule::OnPageChanged(LayoutNode* oldChild, LayoutNode* newChild)
{
	printf("MPVPlayerModule::OnPageChanged()\n");

	assert(oldChild != newChild);

	if (newChild && newChild->ContainsChild(mMediahostLayoutNode) && !mCheckedForEmbedding)
	{
		// attempts to read a nodes window id will definitely fail if the window hasn't been 'realized' yet.
		// this happens the first time the controls become visible afaics
		mCheckedForEmbedding = true;

		mWindowID = mMediahostLayoutNode->GetWindowID();
		mCanEmbed = (mWindowID != -1);

		if (mCanEmbed)
		{
			// we can embed, so setup mpv for embedded video
			SetPropertyInt("wid", mWindowID);

			// allow window resize (previously disabled)
			SetPropertyBool("auto-window-resize", true);

			// set context
			const char* gpuContext = "x11vk,x11egl"; // or x11 although "This is a fallback only, and should not be normally used."
			SetPropertyString("gpu-context", gpuContext);
		}
	}

	if (mPlayingVideo)
	{
		if (newChild && newChild->ContainsChild(mMediahostLayoutNode))
		{
			mWindowID = mMediahostLayoutNode->GetWindowID();
			mCanEmbed = (mWindowID != -1);

			if (mCanEmbed == false)
			{
				printf("show\n");
				EnableVideo(true);
			}
		}
		else if (oldChild && oldChild->ContainsChild(mMediahostLayoutNode))
		{
			if (mCanEmbed == false)
			{
				printf("hide\n");
				EnableVideo(false);
			}
		}
	}
}
