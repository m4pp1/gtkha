#pragma once
#include "common.h"
#include "Modules/ScreenSaver/ScreenSaverModule.h"
#include "Util/Exec.h"

class SwayIdleScreenSaverModule : public ScreenSaverModule
{
public:
	SwayIdleScreenSaverModule(const ModuleSection& moduleConfig, TransientConfig& transientConfig);
	~SwayIdleScreenSaverModule();

	virtual void Tick() override;

	virtual bool IsBlanked() override;
	virtual void ForceBlank() override;

protected:
	friend class Server;
	void SetBlanked(bool blanked);

private:
	void Kill();
	void Run(int seconds);

	static int Bang_EnableScreenSaver(const char* args, Exec::TStringArray* outStrings);
	static int Bang_DisableScreenSaver(const char* args, Exec::TStringArray* outStrings);
	static int Bang_IsScreenSaverEnabled(const char* args, Exec::TStringArray* outStrings);
	static int Bang_BlankNow(const char* args, Exec::TStringArray* outStrings);

private:
	static SwayIdleScreenSaverModule* mThis;
	class Server* mServer = nullptr;
	class ChildProcess* mSwayIdle = nullptr;
	bool mEnabled = false;
	bool mBlanked = false;
	bool mManualBlanked = false;
	bool mPauseToggled = false;
};
