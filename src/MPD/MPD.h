#pragma once
#include "common.h"
#include "Device/Sources/Source.h"
#include "Device/BasicDevice.h"
#include <gtk/gtk.h>

#define SIMPLE_PLAY_STATE
#define NO_EJECT

struct mpd_connection;

class MPD
{
public:
	MPD();

	const std::string& GetLastFolder() const { return mLastFolder; }

	void Attach(GtkWidget* window, GtkWidget* parent, GtkCssProvider* provider);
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

struct MPDDevice : BasicDevice
{
	MPDDevice(DeviceFactory* owner, const TDevicePropertyDefArray& defs, MPD& mpd)
		: BasicDevice(owner, defs)
		, mMPD(mpd)
	{
	}

	MPD& mMPD;

	virtual void GetUIState(UIState& uiState) const override;
	virtual void UIStateChanged(int propID, UIState& uiState, DeviceMessage& message) override;
};

class MPDSource : public Source
{
public:
	MPDSource(const ConfigFile& config, MPD& mpd);

	virtual Device* CreateDevice() override { return new MPDDevice(this, BasicDevice::gDefs, mMPD); }
	virtual void Worker_Populate(WorkerData& workerData, std::vector<Device*>& devices) override;

protected:
	virtual bool Worker_HandleMessage(std::shared_ptr<Message> message, WorkerData& workerData) override;

private:
	MPD& mMPD;
};
