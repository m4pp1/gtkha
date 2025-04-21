#pragma once
#include "common.h"
#include "Modules/MPD/MPDModule.h" //#include "Modules/Module.h"
#include <mpv/client.h>

class MPVPlayerModule : public Module
{
public:
MPVPlayerModule(const ModuleSection& moduleConfig, TransientConfig& transientConfig);
	virtual ~MPVPlayerModule();

	virtual void Tick() override;

	void PopulateMPDState(MPDModule::State& outState);
	enum class Button
	{
		Back,
		Play,
		Forward,
	};
	void ClickButton(Button button);
	void Seek(float value);
	float GetVolume();
	void SetVolume(float value);
	void PlayDirectory(const char* dirname);
	void PlayFiles(const std::vector<MPDModule::DirEntry>& entries);

private:
	bool Ok(int status, const char* param = nullptr) const;
	bool GetPropertyBool(const char* name, bool& outValue) const;
	bool GetPropertyInt(const char* name, int64_t& outValue) const;
	bool GetPropertyString(const char* name, char*& outValue) const;

private:
	mpv_handle* mContext;
	bool mPlayQueued = false;
};
