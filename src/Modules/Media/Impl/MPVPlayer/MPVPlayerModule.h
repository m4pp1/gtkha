#pragma once
#include "common.h"
#include "Modules/Media/MediaModule.h" //#include "Modules/Module.h"
#include <mpv/client.h>

class MPVPlayerModule : public MediaPlayerModule
{
public:
	MPVPlayerModule(const InitParams& initParams);
	virtual ~MPVPlayerModule();

	virtual void InitMainWindow(const InitMainWindowState& initMainWindowState) override;

	virtual void Main_Tick() override;

	virtual bool IsConnected() override;
	virtual void UpdateState() override;
	virtual void SetPlaying(bool) override;
	virtual void TogglePause() override;
	virtual void Prev() override;
	virtual void Next() override;
	virtual void Seek(float) override;
	virtual void SetVolume(float) override;
	virtual void PlayFiles(const std::vector<MediaDatabaseModule::DirEntry>& entries) override;

private:
	void ReadINI();
	void WriteINI();

	bool Ok(int status, const char* param = nullptr, const bool noisy = true) const;
	bool GetPropertyBool(const char* name, bool& outValue, const bool noisy = true) const;
	bool GetPropertyInt(const char* name, int64_t& outValue, const bool noisy = true) const;
	bool GetPropertyString(const char* name, std::string& outValue, const bool noisy = true) const;

private:
	TransientConfig& mTransientConfig;
	mpv_handle* mContext;
	bool mPlayQueued = false;
	__int64_t mSetPlaylistPosQueued = -1;
	__int64_t mSetTimePosQueued = -1;
};
