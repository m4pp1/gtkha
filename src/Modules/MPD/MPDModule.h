#pragma once
#include "common.h"
#include "Modules/Module.h"

#define SIMPLE_PLAY_STATE
#define NO_EJECT

struct mpd_connection;

class SubsonicDBModule; // obviously very evil
class MPVPlayerModule;  // obviously very evil

class MPDModule : public Module
{
public:
	MPDModule(const ModuleSection& moduleConfig, TransientConfig& transientConfig);

	virtual void AddSources(const SecretsReader& secretsConfig, std::vector<Source*>& sources) override;

	struct State
	{
		bool mValid = false;
		bool mIsPlaying = false;

		int mTrackCur = 0;
		int mTrackMax = 0;
		
		int mTimeSecsCur = 0;
		int mTimeSecsMax = 0;
		float mProgress = 0;

		char mDetail[1024] = {};
	};
    virtual void Tick() override;
	const State& GetState() const { return mState; }

    virtual void PauseToggled() override { TogglePause(); }

	const std::string& GetRootFolder() const { return mRoot; }
	const std::string& GetLastFolder() const { return mLastFolder; }

	struct DirEntry
	{
		std::string mName;
		bool mIsDir;
		int mTrack = INT32_MAX; // defaulting to MAX means files with track numbers are listed first
		std::string mID; // identifier from enumerator. may only have meaning to the DB which produced it
	};
	void ReadDirectory(const std::string& path, std::vector<DirEntry>& outDirEntries);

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
	void PlayFiles(const std::vector<DirEntry>& entries);

	SubsonicDBModule* mSubsonicDBModule = nullptr; // obviously very evil
	MPVPlayerModule*  mMPVPlayerModule = nullptr;  // obviously very evil

private:
	void ReadINI();
	void WriteINI();

	std::string mRoot;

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

	State mState;
	bool mInTick = false;

	TransientConfig& mTransientConfig;
	std::string mLastFolder;
};
