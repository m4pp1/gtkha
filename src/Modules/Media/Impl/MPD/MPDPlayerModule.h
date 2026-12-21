#pragma once
#include "Modules/Media/MediaModule.h"

class MPDPlayerModule : public MediaPlayerModule
{
public:
	MPDPlayerModule(const InitParams& initParams);

	virtual bool NeedsDatabase() override { return true; }

	virtual bool IsConnected() override;

	virtual void UpdateState() override;

	virtual void SetPlaying(bool) override;
	virtual void TogglePause() override;

	virtual void Prev() override;
	virtual void Next() override;
	virtual void Stop() override;

	virtual void Seek(float) override;

	virtual void SetVolume(float) override;

	virtual void PlayFiles(const std::vector<MediaDatabaseModule::DirEntry>& entries) override;
};