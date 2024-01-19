#pragma once
#include "common.h"
#include "device/sources/source.h"
#include "device/device.h"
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
	MPDDevice(MPD& mpd)
		: mMPD(mpd)
	{
	}

	MPD& mMPD;

	virtual void GetUIState(UIState& uiState) const override;
	virtual void EnabledClicked(UIState& uiState, DeviceMessage& message) override;
	virtual void ValueChanged(UIState& uiState, DeviceMessage& message) override;
};

class MPDSource : public Source
{
public:
	MPDSource(const ConfigFile& config, MPD& mpd);

	virtual Device* CreateDevice() override { return new MPDDevice(mMPD); }
	virtual void Worker_Populate(WorkerData& workerData, std::vector<Device*>& devices) override;
	virtual Page GetPage() const override { return Page::Audio; }

protected:
	virtual bool Worker_QueueCallback(struct DeviceMessage& message, WorkerData& workerData) override;

private:
	MPD& mMPD;
};
