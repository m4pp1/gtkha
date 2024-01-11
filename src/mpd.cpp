//
// install mpd (daemon) and mpc (command line player)
// pulseaudio runs as a user service, not a system service
// consequently it can't see pulseaudio to be able to output to bluetooth
// accessing user services
// - systemctl --user status pulseaudio.service
// allow mpd to use pulseaudio
// - https://askubuntu.com/questions/555103/mpd-with-pulseaudio
// - change /etc/mpd.conf exactly as shown (ie. including the name of "My PULSE Device")
//   the post below suggests using "127.0.0.1" instead of "localhost"
// - change /etc/pulse/default.pa adding 
//   load-module module-native-protocol-tcp auth-ip-acl=127.0.0.1
//   then systemctl --user restart pulseaudio
// - incidentally ffmpeg has similar issues, ie. this works as local user but not 'su'd as mpd
//   ffmpeg -i test.mp3 -f pulse bluez_sink.AC_80_0A_1F_54_85.a2dp_sink
// configure a samba share in the music database
// - in /etc/mpd.conf
//		music_directory "/home/mappy/Music"
// - you can cifs mount it with (obvs create /mnt/music first and ensure /mnt and /mnt/music are go+rx)
//   mkdir /mnt/music # make a mount point
//   sudo apt-get install cifs-utils # install cifs support
//   sudo mount -t cifs //odroid/music /mnt/music # mount remote share into /mnt/music
//   ln -s /mnt/music /home/mappy/Music/odroid # create a symlink in your home directory to mount point
//
// https://www.musicpd.org/doc/libmpdclient/structmpd__connection.html
// - the mpc connection is async by default, commands are issued with 
// - mpd_send_x(conn) then block and wait for the return value of mpd_response_finish(conn)
//   which actually flushes the command correctly
// - alternately you can use the synchronous versions mpd_run_x(conn) which will block
// examples
// - https://cpp.hotexamples.com/examples/-/-/mpd_send_stop/cpp-mpd_send_stop-function-examples.html
// 

#include "mpd.h"
#include "util/ConfigFile.h"
#include <mpd/connection.h>
#include <mpd/player.h>
#include <mpd/response.h>
#include <mpd/song.h>
#include <mpd/entity.h>
#include <mpd/list.h>
#include <mpd/mixer.h>
#include <mpd/queue.h>
#include <sys/stat.h>
#include <dirent.h>

// volume comes from 'Source', rather than embedding it within the player
#define SOURCE_VOLUME

const float MaxVolume = 100.0f;

const gchar* gControlIcons[] = 
{
	// https://specifications.freedesktop.org/icon-naming-spec/icon-naming-spec-latest.html
	"media-skip-backward",
	"media-playback-start",
	#ifdef SIMPLE_PLAY_STATE
	#else
	"media-playback-pause",
	"media-playback-stop",
	#endif
	"media-skip-forward",
	"media-eject",
};

MPD::MPD()
{
  assert(sizeof(gControlIcons) / sizeof(gControlIcons[0]) == (int)Control::Num);
  memset(mControls, 0, sizeof(mControls));

  ReadINI();
}

void MPD::ReadINI()
{
	ConfigFile ini("mpd.ini");
	if (const ConfigFile::Section* section = ini.GetSection("mpd"))
		if (const char* value = section->GetValue("folder"))
			mLastFolder = value;
}

void MPD::WriteINI()
{
	if (FILE* fout = fopen("mpd.ini", "wt"))
	{
		fprintf(fout, "[mpd]\n");
		fprintf(fout, "folder=%s\n", mLastFolder.c_str());
		fclose(fout);
	}
}

void MPD::Attach(GtkWidget* window, GtkWidget* parent, GtkCssProvider* provider, bool usePages)
{
	mWindow = window;

	//
	const int SliderWidth = 400; // TODO: should be 'fill'
	const int spacing = 0;
	GtkWidget* box;
	GtkStyleContext* context;

  // track details
  GtkWidget* frame;
	if (usePages)
	{
		frame = parent;
	}
	else
	{
		// wrap status in frame
		frame = gtk_frame_new(nullptr);
	  gtk_container_add(GTK_CONTAINER(parent), frame);
	}

  box = gtk_box_new(GTK_ORIENTATION_HORIZONTAL, spacing);
  gtk_container_add(GTK_CONTAINER(frame), box);

  mTimeText = gtk_label_new("");

  mTrackText = gtk_label_new("");
  //gtk_widget_set_size_request(mTrackText, 300, -1);
  //gtk_label_set_max_width_chars(GTK_LABEL(mTrackText), 10);
  gtk_label_set_ellipsize(GTK_LABEL(mTrackText), PANGO_ELLIPSIZE_START);
  gtk_widget_set_hexpand(mTrackText, false);

  gtk_box_pack_start(GTK_BOX(box), mTimeText, false, false, 5);
  gtk_box_pack_start(GTK_BOX(box), mTrackText, false, false, 5);

  // seek
  box = gtk_box_new(GTK_ORIENTATION_HORIZONTAL, spacing);
  gtk_container_add(GTK_CONTAINER(parent), box);

  mTrackPos = gtk_scale_new_with_range(GTK_ORIENTATION_HORIZONTAL, 0, 1, 0.05f);
  gtk_scale_set_draw_value(GTK_SCALE(mTrackPos), false);
  //gtk_widget_set_size_request(mTrackPos, SliderWidth, 1); 
  g_signal_connect(mTrackPos, "value-changed", G_CALLBACK(StaticCallback), this);
  context = gtk_widget_get_style_context(GTK_WIDGET(mTrackPos));
  gtk_style_context_add_provider(context, GTK_STYLE_PROVIDER(provider), GTK_STYLE_PROVIDER_PRIORITY_USER);

  gtk_box_pack_start(GTK_BOX(box), mTrackPos, true, true, 5);

	// controls (TODO: should be centred)
	if (usePages)
	{
		// merge seek and controls onto single line
	}
	else
	{
	 	box = gtk_box_new(GTK_ORIENTATION_HORIZONTAL, spacing);
	  gtk_container_add(GTK_CONTAINER(parent), box);
	}

  GtkWidget* toolbar = gtk_toolbar_new();
  //gtk_toolbar_set_icon_size(GTK_TOOLBAR(toolbar), GTK_ICON_SIZE_LARGE_TOOLBAR);
  gtk_toolbar_set_style(GTK_TOOLBAR(toolbar), GTK_TOOLBAR_ICONS);

  for(int i = 0; i < (int)Control::Num; i++)
  {
    if (GtkWidget* button = (GtkWidget*)gtk_toggle_tool_button_new())
    {
  		gtk_tool_button_set_icon_name(GTK_TOOL_BUTTON(button), gControlIcons[i]);

  		#if 0 // stock item size
  		GtkWidget* icon_widget = gtk_tool_button_get_icon_widget(GTK_TOOL_BUTTON(button));
  		assert(icon_widget);
  		#else // embiggen
  		// - https://docs.gtk.org/gtk3/class.IconTheme.html
			// - https://stackoverflow.com/questions/12521134/gtktoolbutton-with-custom-icon-but-of-stock-icon-size
			// 	 didn't actually work, but good ideas
  		GError *error = NULL;
  		GtkIconTheme *icon_theme = gtk_icon_theme_get_default();
  		assert(icon_theme);
  		GdkPixbuf *pixbuf = gtk_icon_theme_load_icon(
  			icon_theme,
				gControlIcons[i], // icon name
				48, // icon size (48)
				(GtkIconLookupFlags)0,  // flags
				&error);
  		assert(pixbuf);
			GtkWidget *tray_icon = gtk_image_new_from_pixbuf(pixbuf);
			assert(tray_icon);
			gtk_tool_button_set_icon_widget(GTK_TOOL_BUTTON(button), tray_icon);
  		#endif

	    g_signal_connect(button, "clicked", G_CALLBACK(StaticCallback), this);
			gtk_toolbar_insert(GTK_TOOLBAR(toolbar), GTK_TOOL_ITEM(button), -1);

	    mControls[i] = button;
    }
    else
  		printf("failed creating toolbar button %d\n", i);
  }

  if (usePages)
	  gtk_box_pack_start(GTK_BOX(box), toolbar, false, false, 5);
	else
	  gtk_box_pack_start(GTK_BOX(box), toolbar, true, false, 5);

	#ifdef SOURCE_VOLUME
	// use MPDDevice
	#else	
  // volume
  box = gtk_box_new(GTK_ORIENTATION_HORIZONTAL, spacing);
  gtk_container_add(GTK_CONTAINER(parent), box);

  mVolume = gtk_scale_new_with_range(GTK_ORIENTATION_HORIZONTAL);

  gtk_widget_set_size_request(mVolume, SliderWidth, 1);
  g_signal_connect(mVolume, "value-changed", G_CALLBACK(StaticCallback), this);
  context = gtk_widget_get_style_context(GTK_WIDGET(mVolume));
  gtk_style_context_add_provider(context, GTK_STYLE_PROVIDER(provider), GTK_STYLE_PROVIDER_PRIORITY_USER);

  gtk_box_pack_start(GTK_BOX(box), mVolume, false, false, 5);
	#endif

  // force an update so the ui starts populated
	Tick();
}

// https://github.com/MusicPlayerDaemon/libmpdclient/blob/master/src/example.c
void MPD::Tick()
{
	mInTick = true;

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

				#ifdef SIMPLE_PLAY_STATE
				gtk_toggle_tool_button_set_active(GTK_TOGGLE_TOOL_BUTTON(mControls[(int)Control::Play ]), state == MPD_STATE_PLAY );
				#else
				gtk_toggle_tool_button_set_active(GTK_TOGGLE_TOOL_BUTTON(mControls[(int)Control::Play ]), state == MPD_STATE_PLAY );
				gtk_toggle_tool_button_set_active(GTK_TOGGLE_TOOL_BUTTON(mControls[(int)Control::Pause]), state == MPD_STATE_PAUSE);
				gtk_toggle_tool_button_set_active(GTK_TOGGLE_TOOL_BUTTON(mControls[(int)Control::Stop ]), state == MPD_STATE_STOP );
				#endif

				int curr_track = mpd_status_get_song_pos(status);
				int num_tracks = mpd_status_get_queue_length(status);

				// track pos
				unsigned curr = mpd_status_get_elapsed_ms(status) / 1000;
				unsigned leng = mpd_status_get_total_time(status);
				float progress = float(curr) / float(leng);
			  gtk_range_set_value(GTK_RANGE(mTrackPos), progress);

			  char text[256];
			  sprintf(text, "%02d/%02d %dm%02ds", 
			  	curr_track >=0 ? (curr_track + 1) : curr_track, num_tracks,
			  	curr / 60, curr % 60);
			  gtk_label_set_label(GTK_LABEL(mTimeText), text);

			  // volume
				#ifdef SOURCE_VOLUME
				// TODO: ideally we would have some way of updating the device
				#else			  
			  int volume = (float)mpd_status_get_volume(status) / MaxVolume;
			  gtk_range_set_value(GTK_RANGE(mVolume), (float)volume);
			  #endif

				mpd_status_free(status);
			}

			// do something else...
			if (!mpd_response_next(conn))
				printf("mpd_response_next failed\n");

		  // status text (sample code loops both for song and tags)
		  char detail[2048] = {0};
		  if (mpd_song* song = mpd_recv_song(conn))
		  {
			  const char* artist = nullptr;
			  const char* track = nullptr;
			  const char* name = nullptr;
			  const char* uri = nullptr;

		  	//printf("mpd_recv_song() ok\n");
		  	artist = mpd_song_get_tag(song, MPD_TAG_ARTIST, 0);
		  	track = mpd_song_get_tag(song, MPD_TAG_TRACK, 0);
		  	name = mpd_song_get_tag(song, MPD_TAG_NAME, 0);
		  	uri = mpd_song_get_uri(song);
		  	//printf("uri:%s\n", uri);

		  	if (artist && track && name)
		  	{
				  sprintf(detail, "%s - %s - %s", artist, track, name);
		  	}
		  	else
		  	{
				  while(const char* slash = strchr(uri, '/'))
				  	uri = slash + 1;

		  		strcpy(detail,uri);
		  	}

		  	mpd_song_free(song);
			}

		  gtk_label_set_label(GTK_LABEL(mTrackText), detail);
		}
		else
			printf("mpd_run_status() failed\n");

		mpd_connection_free(conn);
	}

	mInTick = false;
}

void MPD::StaticCallback(GtkWidget* widget, gpointer data)
{
	MPD* mpd = (MPD*)data;
	assert(mpd);

	if (mpd->mInTick)
		return;

	for(int i = 0; i < (int)Control::Num; ++i)
		if (mpd->mControls[i] == widget)
		{
			mpd->ControlClicked((Control)i);
			return;
		}

	if (widget == mpd->mTrackPos)
	{
	  float value = gtk_range_get_value(GTK_RANGE(widget));
	  mpd->Seek(value);
		return;
	}

	#ifdef SOURCE_VOLUME
	#else
	if (widget == mpd->mVolume)
	{
	  float value = gtk_range_get_value(GTK_RANGE(widget));
	  mpd->SetVolume(value);
		return;
	}
	#endif

	assert(false);
}

void MPD::ControlClicked(Control control)
{
	printf("mpd: clicked %d\n", (int)control);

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
			case Control::Eject:
				Browse();
				break;
			}

			mInTick = true;
			if (GtkToggleToolButton* toggle = GTK_TOGGLE_TOOL_BUTTON(mControls[(int)control]))
			{
				bool newState = false;
				#ifdef SIMPLE_PLAY_STATE
				if (control == Control::Play)
					newState = IsPlaying(); // synchronous, so implies above call must also be sync
				#endif
				gtk_toggle_tool_button_set_active(toggle, newState);
			}
			mInTick = false;

			if (!ok)
		    fprintf(stderr, "%s\n", mpd_connection_get_error_message(conn));
		}

		mpd_connection_free(conn);
	}
  else
    fprintf(stderr, "Out of memory\n");
}

void MPD::Seek(float value)
{
	if (mpd_connection* conn = mpd_connection_new(NULL, 0, 0))
	{
		if (mpd_status* status = mpd_run_status(conn))
		{
			unsigned leng = mpd_status_get_total_time(status);
			float seekSecs = value * (float)leng;
			mpd_run_seek_current(conn, seekSecs, false); // TODO: likely needn't be synchronous

			printf("seek %.02f -> %d secs\n", value, seekSecs);

			mpd_status_free(status);
		}
		mpd_connection_free(conn);
	}
}

float MPD::GetVolume() const
{
	float volume = 1.0f;

	if (mpd_connection* conn = mpd_connection_new(NULL, 0, 0))
	{
		if (mpd_status* status = mpd_run_status(conn))
		{
			volume = mpd_status_get_volume(status) / MaxVolume; // cache scaled volume to de-dupe?
			mpd_status_free(status);
		}

		mpd_connection_free(conn);
	}

	return volume;
}

void MPD::SetVolume(float value)
{
	if (mpd_connection* conn = mpd_connection_new(NULL, 0, 0))
	{
		mpd_run_set_volume(conn, (int)(value * MaxVolume)); // TODO: async

		mpd_connection_free(conn);
	}
}

void MPD::SetPlaying(bool playing)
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

bool MPD::IsPlaying()
{
	bool isPlaying = false;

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

	return isPlaying;
}

void MPD::TogglePause()
{
	SetPlaying(!IsPlaying());
}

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

	    std::vector<std::string> files;
	    if (DIR* dir = opendir(dirname))
	    {
	    	while(dirent* dirent = readdir(dir))
	    	{
	    		if ((dirent->d_type & DT_DIR) == 0)
	    		{
	    			const char* filename = dirent->d_name;
	    			const char* ext = strrchr(filename, '.');
	    			if (ext && !strcasecmp(ext, ".mp3")) // TODO: extension whitelist (tbh we just need to blacklist m3u etc)
	    				;
	    			else
	    			{
	    				printf("x %s\n", filename);
	    				continue;
	    			}

	    			std::string pathedFilename = dirname + std::string("/") + std::string(filename);
	    			files.push_back(pathedFilename);
	    			printf("- %s\n", filename);
	    		}
	    	}
	    	closedir(dir);
	    }
	    else
	    	printf("mpd: opendir() failed\n");

	    std::sort(files.begin(), files.end());

			if (mpd_connection* conn = mpd_connection_new(NULL, 0, 0))
			{
				// TODO: most of this doesn't need to be blocking
				mpd_run_clear(conn);
				for(const std::string file : files)
				{
					bool ok = mpd_run_add(conn, file.c_str());
					if (!ok)
						printf("mpd: add failed %s (%s)\n", file.c_str(), mpd_connection_get_error_message(conn));
				}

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
	  }
		gtk_widget_destroy(dialog);
	}
}

void row_selected(GtkListBox* self, GtkListBoxRow* row, gpointer user_data)
{
	int index = gtk_list_box_row_get_index(row);
	printf("selected %d\n", index);
}

void MPD::BrowserAttach(GtkWidget* parent)
{
	if (GtkWidget* hbox = gtk_box_new(GTK_ORIENTATION_HORIZONTAL, 0))
	{
		// GTK_ICON_SIZE_DIALOG = 48px
		GtkWidget* home = gtk_button_new_from_icon_name("go-home", GTK_ICON_SIZE_DIALOG);
		gtk_box_pack_start(GTK_BOX(hbox), home, false, false, 5);

		GtkWidget* path = gtk_label_new("a path goes here");
		//gtk_widget_set_hexpand(path, true);
		gtk_box_pack_start(GTK_BOX(hbox), path, true, true, 5);

		GtkWidget* back = gtk_button_new_from_icon_name("go-up", GTK_ICON_SIZE_DIALOG);
		gtk_box_pack_start(GTK_BOX(hbox), back, false, false, 5);

		#if 0
		gtk_container_add(GTK_CONTAINER(hbox), home);
		gtk_container_add(GTK_CONTAINER(hbox), path); // expand
		gtk_container_add(GTK_CONTAINER(hbox), back);
		#else
		#endif

		gtk_container_add(GTK_CONTAINER(parent), hbox);
		//gtk_box_pack_start(GTK_BOX(parent), hbox, true, true, 5);
	}

	if (GtkWidget* scroll = gtk_scrolled_window_new(nullptr, nullptr))
	{
		// https://fossies.org/linux/gtk+/examples/listbox-dnd.c
		if (GtkWidget* listbox = gtk_list_box_new())
		{
			// https://stackoverflow.com/questions/66448916/how-do-i-change-the-text-size-of-a-gtklabel-using-gtk-label-set-attributes
			PangoAttrList* attrlist = pango_attr_list_new();
			PangoFontDescription* font_desc = pango_font_description_new();
			pango_font_description_set_size(font_desc, 24 * PANGO_SCALE); // eg. 36
			PangoAttribute * attr = pango_attr_font_desc_new(font_desc);
			pango_attr_list_insert(attrlist, attr);

			for(int i = 0; i < 64; ++i)
			{
				char a[64];
				sprintf(a, "%d list item", i);

				if (GtkWidget* row = gtk_list_box_row_new())
				{
					if (GtkWidget* label = gtk_label_new(a))
					{
						gtk_label_set_attributes(GTK_LABEL(label), attrlist);
						gtk_container_add(GTK_CONTAINER(row), label);
					}

					gtk_list_box_insert(GTK_LIST_BOX(listbox), row, -1);
				}
			}
			g_signal_connect(listbox, "row-selected", G_CALLBACK(row_selected), this);

			gtk_container_add(GTK_CONTAINER(scroll), listbox);
		}
		gtk_box_pack_start(GTK_BOX(parent), scroll, true, true, 5);
	}

	if (GtkWidget* hbox = gtk_box_new(GTK_ORIENTATION_HORIZONTAL, 0))
	{
		GtkWidget* ok = gtk_button_new_with_label("Load");
		gtk_box_pack_start(GTK_BOX(hbox), ok, true, true, 5);

		gtk_container_add(GTK_CONTAINER(parent), hbox);
	}
}

//
//
//

void MPDDevice::GetUIState(UIState& uiState) const
{
  Device::GetUIState(uiState);

	MPDSource* source = (MPDSource*)mSource;

	uiState.mEnableButtonPressed = source->IsPlaying();
	uiState.mValue = source->GetVolume();
	//uiState.mMax = MaxVolume;
}

void MPDDevice::EnabledClicked(UIState& uiState, SourceMessage& message)
{
	MPDSource* source = (MPDSource*)mSource;

	source->SetPlaying(uiState.mEnableButtonPressed);
	uiState.mEnableButtonPressed = source->IsPlaying();
}

void MPDDevice::ValueChanged(UIState& uiState, SourceMessage& message)
{
	MPDSource* source = (MPDSource*)mSource;
	source->SetVolume(uiState.mValue);
}

//
//
//

MPDSource::MPDSource(const ConfigFile& config, MPD& mpd)
	: Source(config, "mpd")
	, mMPD(mpd)
{
}

void MPDSource::Worker_Populate(WorkerData& workerData, std::vector<Device*>& devices)
{
#ifdef SOURCE_VOLUME
	MPDDevice* device = new MPDDevice;

	//device->mIDInt = 6060842;
	device->mIniID = device->mSourceID = device->mPrettyName = "mpd";
	device->mSource = this;

	devices.push_back(device);
#endif
}

bool MPDSource::Worker_QueueCallback(struct SourceMessage& message, WorkerData& workerData) 
{
	// note: EnabledClicked/ValueChanged() will still cause this to be called
	// but since we needed to update the ui from the result, payload is there instead

	return true;
}
