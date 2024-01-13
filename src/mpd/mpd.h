#pragma once
#include "common.h"
#include "sources/source.h"
#include <gtk/gtk.h>

#define SIMPLE_PLAY_STATE

struct mpd_connection;

class MPD
{
public:
	MPD();

	const std::string& GetLastFolder() const { return mLastFolder; }

	void Attach(GtkWidget* window, GtkWidget* parent, GtkCssProvider* provider, bool usePages);
	void Tick();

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
  	Eject,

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
	void Browse();

	bool mInTick = false;

	std::string mLastFolder;
};

struct MPDDevice : Device
{
  virtual void GetUIState(UIState& uiState) const override;
  virtual void EnabledClicked(UIState& uiState, SourceMessage& message) override;
  virtual void ValueChanged(UIState& uiState, SourceMessage& message) override;
};

class MPDSource : public Source
{
public:
  MPDSource(const ConfigFile& config, MPD& mpd);

  virtual Device* CreateDevice() override { return new MPDDevice; }
  virtual void Worker_Populate(WorkerData& workerData, std::vector<Device*>& devices) override;
  virtual Page GetPage() const override { return Page::Audio; }

  bool IsPlaying() const { return mMPD.IsPlaying(); }
  void SetPlaying(bool playing) { mMPD.SetPlaying(playing); }

  float GetVolume() const { return mMPD.GetVolume(); }
  void SetVolume(float volume) { mMPD.SetVolume(volume); }

protected:
	virtual bool Worker_QueueCallback(struct SourceMessage& message, WorkerData& workerData) override;

private:
	MPD& mMPD;
};
