#pragma once
#include "common.h"
#include "Modules/Media/MediaModule.h" //#include "Modules/Module.h
#include "Layout/Node/Container/StackContainerLayoutNode.h"
#include "Util/Exec.h"
#include <mpv/client.h>

class MediaHostUILayoutNode;

class MPVPlayerModule : public MediaPlayerModule, StackContainerLayoutNode::PageChangedCallback
{
public:
	MPVPlayerModule(const InitParams& initParams);
	virtual ~MPVPlayerModule();

	virtual void InitMainWindow(const InitMainWindowState& initMainWindowState) override;

	virtual void Main_Tick(float dt) override;

	virtual bool NeedsDatabase() override { return false; }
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

	// StackContainerLayoutNode::PageChangedCallback
	virtual void OnPageChanged(LayoutNode* oldChild, LayoutNode* newChild) override;

private:
	static MPVPlayerModule* gThis;
	static int Bang_PlayFile(const char* args, Exec::TStringArray* outStrings)
	{
		if (gThis)
			gThis->Bang_PlayFile(args);
		return 0;
	}
	void Bang_PlayFile(const char* args);

private:
	void ReadINI();
	void WriteINI();

	void EnableVideo(const bool enable);

	bool Ok(int status, const char* param = nullptr, const bool noisy = true) const;
	bool GetPropertyBool(const char* name, bool& outValue, const bool noisy = true) const;
	bool GetPropertyInt(const char* name, int64_t& outValue, const bool noisy = true) const;
	bool GetPropertyString(const char* name, std::string& outValue, const bool noisy = true) const;
	bool SetPropertyBool(const char* name, bool value, const bool noisy = true) const;
	bool SetPropertyInt(const char* name, __int64_t value, const bool noisy = true) const;
	bool SetPropertyString(const char* name, const char* value, const bool noisy = true) const;

private:
	TransientConfig& mTransientConfig;
	bool mReloadPlaylist = true;
	std::string mVO;
	mpv_handle* mContext;
	bool mPlayQueued = false;
	__int64_t mSetPlaylistPosQueued = -1;
	__int64_t mSetTimePosQueued = -1;

	StackContainerLayoutNode* mStackLayoutNode;
	MediaHostUILayoutNode* mMediahostLayoutNode;
	bool mCheckedForEmbedding = false;
	__int64_t mWindowID = -1;
	bool mCanEmbed = false;
	bool mPlayingVideo = false;
};
