#pragma once
#include "common.h"
#include "Modules/Module.h"

class ScreenSaverModule : public Module
{
public:
	ScreenSaverModule(const ModuleSection& moduleConfig, TransientConfig& transientConfig);
	virtual ~ScreenSaverModule() {}

	virtual void InitMainWindow(GtkWindow* window);
	virtual void Tick();

	void DebugSetFakeBlanking(bool fakeBlanking) { mDebugFakeBlanking = fakeBlanking; }

	typedef void (*OnScreenSaverBlankedState)(bool blanked);
	void SetOnScreenSaverBlankedState(OnScreenSaverBlankedState handler) { mHandler = handler; }

	virtual bool IsBlanked() = 0;
	virtual void ForceBlank() = 0;

	virtual void PauseToggled() override;

protected:
	void CallBlankedHandler(bool blanked);

	bool mDebugFakeBlanking = false;

private:
	bool mOldInScreenSaver = false;
	bool mCurInScreenSaver = false;

	bool mInScreenSaver = false;

	OnScreenSaverBlankedState mHandler = nullptr;
};
