#pragma once
#include "common.h"
#include "Modules/Module.h"
#include "Modules/WebServer/WebServerModule.h"

class MediaDatabaseModule : public Module
{
public:
	MediaDatabaseModule(const InitParams& initParams)
		: Module(initParams)
	{
	}

	struct DirEntry
	{
		std::string mName;
		bool mIsDir;
		bool mInDatabase = true;
		bool mIsVideo = false;
		int mTrack = INT32_MAX; // defaulting to MAX means files with track numbers are listed first
		std::string mID; // identifier from enumerator. may only have meaning to the DB which produced it
		enum class EURIType
		{
			None,
			Local,
			StreamURI,
		} mURIType = EURIType::None;
		std::string mURI;

		static bool comparitor(const DirEntry& a, const DirEntry& b)
		{
			int dirDiff = !a.mIsDir - !b.mIsDir; // negation ensures directories come first
			if (dirDiff)
				return dirDiff < 0;

			int trackDiff = a.mTrack - b.mTrack;
			if (trackDiff)
				return trackDiff < 0;

			return strcmp(a.mName.c_str(), b.mName.c_str()) < 0;
		}
	};

	virtual void LoadSecrets(const SecretsReader& secretsConfig) {}
	virtual void ReadDirectory(const char* dirname, std::vector<DirEntry>& outDirEntries) = 0;
	virtual void Rescan(std::string& dirname) = 0;
	virtual bool Worker_GetStatus(std::string& outStatus) { return false; } // note: providing an implementation implies this database allows multithreading
};

class MediaPlayerModule : public Module
{
public:
	MediaPlayerModule(const InitParams& initParams)
		: Module(initParams)
	{
	}

	virtual bool NeedsDatabase() = 0;

	virtual bool IsConnected() = 0;

	struct State
	{
		bool mValid = false;
		bool mIsPlaying = false;
		float mVolume = 1.0f;

		int mTrackCur = 0;
		int mTrackMax = 0;
		
		int mTimeSecsCur = 0;
		int mTimeSecsMax = 0;
		float mProgress = 0;

		char mDetail[1024] = {};
	};
	virtual void UpdateState() = 0; // update mState
	const State& GetState() const { return mState; }

	bool IsPlaying() const { return mState.mIsPlaying; }
	virtual void SetPlaying(bool) = 0;
	virtual void TogglePause() = 0;

	virtual void Prev() = 0;
	virtual void Next() = 0;

	virtual void Stop() = 0;

	virtual void Seek(float) = 0;

	virtual void SetVolume(float val) { mState.mVolume = val; } // derived classes still need to implement this, but we'll update the cached value
	float GetVolume() const { return mState.mVolume; }

	virtual void PlayFiles(const std::vector<MediaDatabaseModule::DirEntry>& entries) = 0;

	void Duck(int delta);

protected:
	State mState;
	float mDuckMul = 1.0f;
	int mDuckCount = 0;
};

class MediaModule : public Module, WebHook
{
public:
	MediaModule(const InitParams& initParams);
	~MediaModule();

	virtual void InitMainWindow(const InitMainWindowState& initMainWindowState) override;

	virtual void AddSources(const SecretsReader& secretsConfig, std::vector<Source*>& sources) override;
	virtual bool CreateUINode(const HNode* hNode, LayoutNode* parentLayoutNode, const LayoutNodeInitData& init, const bool bTest, UILayoutNode** outNode) override;

    virtual void Main_Tick(float dt) override;
    virtual void PauseToggled() override;

	MediaPlayerModule& GetPlayer() { assert(mPlayer); return *mPlayer; }
	bool HasDatabase() const { return mDatabase != nullptr; }
	MediaDatabaseModule& GetDatabase() { assert(mDatabase); return *mDatabase; }

	const std::string& GetRootFolder() const { return mRoot; }
	const std::string& GetLastFolder() const { return mLastFolder; }

	void ReadDirectory(const std::string& path, std::vector<MediaDatabaseModule::DirEntry>& outDirEntries);
	void ConfigChanged() { WriteINI(); }

	// WebHook
	virtual std::string Inject() const override;
	virtual bool Respond(const char* url) override;

private:
	void ReadINI();
	void WriteINI();

	class StackContainerLayoutNode* mStackLayoutNode = nullptr;
	class MediaHostUILayoutNode* mMediaHostUILayoutNode = nullptr;
	MediaPlayerModule* mPlayer = nullptr;
	MediaDatabaseModule* mDatabase = nullptr;
	WebServerModule* mWebServer = nullptr;

	std::string mRoot;

	bool mInTick = false;

	TransientConfig& mTransientConfig;
	std::string mLastFolder;

	std::string mLastWebHookURL;
};
