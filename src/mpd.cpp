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
//   then restart pulseaudio service (--user)
// - incidentally ffmpeg has similar issues, ie. this works as local user but not 'su'd as mpd
//   ffmpeg -i test.mp3 -f pulse bluez_sink.AC_80_0A_1F_54_85.a2dp_sink
// configure a samba share in the music database
// - in /etc/mpd.conf
// - comment out the db_file line
// - add/uncomment
//		music_directory "smb://odroid/music"
//		database {
//        plugin "proxy"
//        host "fileserver.local"
//		}
// - you can cifs mount it with (obvs create /mnt/music first and ensure /mnt and /mnt/music are go+rx)
//   sudo mount -t cifs //odroid/music /mnt/music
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
#include <mpd/connection.h>
#include <mpd/player.h>
#include <mpd/response.h>

const gchar* gControlIcons[] = 
{
	// https://specifications.freedesktop.org/icon-naming-spec/icon-naming-spec-latest.html
	"media-skip-backward",
	"media-playback-start",
	"media-playback-pause",
	"media-playback-stop",
	"media-skip-forward",
	"media-eject",
};

MPD::MPD()
{
  assert(sizeof(gControlIcons) / sizeof(gControlIcons[0]) == (int)Control::Num);
  memset(mControls, 0, sizeof(mControls));
}

void MPD::Attach(GtkWidget* window)
{
	const int spacing = 0;
  GtkWidget* box = gtk_box_new(GTK_ORIENTATION_HORIZONTAL, spacing);
  gtk_container_add(GTK_CONTAINER(window), box);

  GtkWidget* toolbar = gtk_toolbar_new();
  gtk_toolbar_set_style(GTK_TOOLBAR(toolbar), GTK_TOOLBAR_ICONS);

  for(int i = 0; i < (int)Control::Num; i++)
  {
    if (GtkWidget* button = (GtkWidget*)gtk_tool_button_new(nullptr, nullptr))
    {
  		gtk_tool_button_set_icon_name(GTK_TOOL_BUTTON(button), gControlIcons[i]);
	    g_signal_connect(button, "clicked", G_CALLBACK(StaticCallback), this);
			gtk_toolbar_insert(GTK_TOOLBAR(toolbar), GTK_TOOL_ITEM(button), -1);

	    mControls[i] = button;
    }
    else
  		printf("failed creating toolbar button %d\n", i);
  }

  gtk_box_pack_start(GTK_BOX(box), toolbar, FALSE, FALSE, 5);
}

void MPD::StaticCallback(GtkWidget* widget, gpointer data)
{
	MPD* mpd = (MPD*)data;
	assert(mpd);

	for(int i = 0; i < (int)Control::Num; ++i)
		if (mpd->mControls[i] == widget)
		{
			mpd->ControlClicked((Control)i);
			return;
		}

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
			case Control::Play:
				ok = mpd_run_play(conn);
				break;
			case Control::Pause:
				ok = mpd_run_pause(conn, true);
				break;
			case Control::Stop:
				ok = mpd_run_stop(conn);
				break;
			case Control::Forward:
				ok = mpd_run_next(conn);
				break;
			case Control::Eject:
				break;
			}

			if (!ok)
		    fprintf(stderr, "%s\n", mpd_connection_get_error_message(conn));
		}

		mpd_connection_free(conn);
	}
  else
    fprintf(stderr, "Out of memory\n");
}
