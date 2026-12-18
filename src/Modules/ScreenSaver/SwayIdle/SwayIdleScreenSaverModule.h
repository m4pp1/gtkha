#pragma once
#include "common.h"
#include "Modules/ScreenSaver/ScreenSaverModule.h"
#include "Util/Exec.h"

class SwayIdleScreenSaverModule : public ScreenSaverModule
{
public:
	SwayIdleScreenSaverModule(const InitParams& initParams);
	~SwayIdleScreenSaverModule();

	virtual void InitMainWindow(const InitMainWindowState& initMainWindowState) override;
	virtual void Main_Tick(float dt) override;
	virtual void HighFrequencyTick() override;

	virtual bool IsBlanked() override;
	virtual void ForceBlank() override;

protected:
	friend class Server;
	void SetBlanked(bool blanked);

private:
	void Kill();
	void Run(int seconds);

	void SetEnabled(bool enabled);
	void BlankNow();
	void UnblankNow();
	
	static int Bang_EnableScreenSaver(const char* args, Exec::TStringArray* outStrings) { mThis->SetEnabled(true); return 0; }
	static int Bang_DisableScreenSaver(const char* args, Exec::TStringArray* outStrings) { mThis->SetEnabled(false); return 0; }
	static int Bang_IsScreenSaverEnabled(const char* args, Exec::TStringArray* outStrings) { return mThis->mEnabled ? 0 : 1; }
	static int Bang_BlankNow(const char* args, Exec::TStringArray* outStrings) { mThis->BlankNow(); return 0; }
	static int Bang_UnblankNow(const char* args, Exec::TStringArray* outStrings) { mThis->UnblankNow(); return 0; }

private:
	static SwayIdleScreenSaverModule* mThis;
	TransientConfig& mTransientConfig;
	class Server* mServer = nullptr;
	class ChildProcess* mSwayIdle = nullptr;
	bool mEnabled = false;
	bool mBlanked = false;
	bool mManualBlanked = false;
	bool mPauseToggled = false;
};
