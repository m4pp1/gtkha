#pragma once
#include "common.h"
#include <gtk/gtk.h>

struct mpd_connection;

class MPD
{
public:
	MPD();

	void Attach(GtkWidget* window, GtkWidget* parent, GtkCssProvider* provider);
	void Tick();

	void Play();
	void Pause();

private:
	void ReadINI();
	void WriteINI();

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
  GtkWidget* mWindow = nullptr;

  GtkWidget* mControls[(int)Control::Num];

  GtkWidget* mTrackPos = nullptr;

  GtkWidget* mTimeText = nullptr;
  GtkWidget* mTrackText = nullptr;

  GtkWidget* mVolume = nullptr;

	static void StaticCallback(GtkWidget* widget, gpointer data);
	void ControlClicked(Control control);
	void Seek(float value);
	void SetVolume(float value);
	void Browse();

	bool mInTick = false;

	std::string mLastFolder;
};
