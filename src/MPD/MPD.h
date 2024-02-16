#pragma once
#include "common.h"
#include <gtk/gtk.h>

#define SIMPLE_PLAY_STATE
#define NO_EJECT

struct mpd_connection;
struct UIState;

class MPD
{
public:
	MPD();

	const std::string& GetLastFolder() const { return mLastFolder; }

	void Attach(GtkWidget* window, GtkWidget* parent, GtkCssProvider* provider);
	void Tick();

	void PopulateUI(UIState& uiState);
	void UI_ClickPrev() { ControlClicked(Control::Back); }
	void UI_ClickNext() { ControlClicked(Control::Forward); }
	void UI_Seek(float value) { Seek(value); }

	bool IsConnected() const;

	bool IsPlaying();
	void SetPlaying(bool playing);
	void TogglePause();

	void SetVolume(float value);
	float GetVolume() const;

	void PlayDirectory(const char* dirname);

private:
	void ReadINI();
	void WriteINI();

	enum class Control
	{
		Back,
		Play,
		#ifdef SIMPLE_PLAY_STATE
		#else
		Pause,
		Stop,
		#endif
		Forward,
		#ifdef NO_EJECT
		#else
		Eject,
		#endif

		Num
	};
	GtkWidget* mWindow = nullptr;

	GtkWidget* mControls[(int)Control::Num];

	GtkWidget* mTrackPos = nullptr;

	GtkWidget* mTimeText = nullptr;
	GtkWidget* mTrackText = nullptr;
	GtkWidget* mNegativeTimeText = nullptr;

	GtkWidget* mVolume = nullptr;

	static void StaticCallback(GtkWidget* widget, gpointer data);
	void ControlClicked(Control control);
	void Seek(float value);
	#ifdef NO_EJECT
	#else
	void Browse();
	#endif

	bool mInTick = false;

	std::string mLastFolder;
};
