#pragma once
#include "common.h"

#define SIMPLE_PLAY_STATE
#define NO_EJECT

struct mpd_connection;
struct UIState;

class MPD
{
public:
	MPD();

	// for now, just expose something to read the current state
	// ultimately: store this in a member, update it from a (module?) tick, then reuse it in [also main thread] PopulateUI() and add cache accessor
	struct State
	{
		bool mIsPlaying = false;

		int mTrackCur = 0;
		int mTrackMax = 0;
		
		int mTimeSecsCur = 0;
		int mTimeSecsMax = 0;
		float mProgress = 0;
	};
	void ReadState(State& outState);

	const std::string& GetLastFolder() const { return mLastFolder; }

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

	void ControlClicked(Control control);
	void Seek(float value);
	#ifdef NO_EJECT
	#else
	void Browse();
	#endif

	bool mInTick = false;

	std::string mLastFolder;
};
