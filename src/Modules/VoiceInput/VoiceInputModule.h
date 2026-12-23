#pragma once
#include "common.h"
#include "UI/UIDialog.h"
#include "Modules/Module.h"
#include "Util/Exec.h"
#include "Util/HistoryBuffer.h"

class POpenWrapper;
class MediaModule;

class VoiceInputCallback
{
public:
	virtual void VoiceCallback(bool success, const char* text) = 0;
};

class VoiceInputModule : public Module, public UIDialog::Callback
{
public:
	VoiceInputModule(const InitParams& initParams);
	virtual ~VoiceInputModule();

	void Request(VoiceInputCallback* callback);

	virtual void InitMainWindow(const InitMainWindowState& initMainWindowState) override;
	virtual void DestroyMainWindow() override;

	virtual void Main_Tick(float dt) override;

private:
	static VoiceInputModule* mThis;
	std::string mDevice;
	std::string mServer;

	MediaModule* mMediaModule = nullptr;
	UIMain* mUIMain = nullptr;

	VoiceInputCallback* mCallback = nullptr;
	UIDialog* mDialog = nullptr;
	
	POpenWrapper* mOpenWrapper = nullptr;
	HistoryBuffer mHistory;

	void UpdateLabel();

	static int Static_Bang_Request(const char* args, Exec::TStringArray* outStrings) { return mThis->Bang_Request(args, outStrings); }
	int Bang_Request(const char* args, Exec::TStringArray* outStrings);

	virtual void DialogCallback(int button) override;
	void CallbackAndCleanUp(bool success);
};
