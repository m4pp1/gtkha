#pragma once
#include "common.h"
#include <gtk/gtk.h>

struct mpd_connection;

class MPD
{
public:
	MPD();

	void Attach(GtkWidget* window);

private:
  enum class Control
  {
  	Back,
  	Play,
  	Pause,
  	Stop,
  	Forward,
  	Eject,

  	Num
  };
  GtkWidget* mControls[(int)Control::Num];

	static void StaticCallback(GtkWidget* widget, gpointer data);
	void ControlClicked(Control control);
};
