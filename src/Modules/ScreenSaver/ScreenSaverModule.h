#pragma once
#include "common.h"
#include "Modules/Module.h"

class ScreenSaverModule : public Module
{
public:
	ScreenSaverModule(const InitParams& initParams);
	virtual ~ScreenSaverModule() {}

	virtual void InitMainWindow(const InitMainWindowState& initMainWindowState) override;
	virtual void DestroyMainWindow() override;
	virtual void Main_Tick(float dt) override;

	void SetTickServerInHighFrequencyTick(bool tickServerInHighFrequencyTick) { mTickServerInHighFrequencyTick = tickServerInHighFrequencyTick; }
	virtual void HighFrequencyTick() {}

	typedef void (*OnScreenSaverBlankedState)(bool blanked);
	void SetOnScreenSaverBlankedState(OnScreenSaverBlankedState handler) { mHandler = handler; }
	OnScreenSaverBlankedState GetOnScreenSaverBlankedState() { return mHandler; }

	virtual bool IsBlanked() = 0;
	virtual void ForceBlank() = 0;

	virtual void PauseToggled() override;

protected:
	void CallBlankedHandler(bool blanked);
	bool mTickServerInHighFrequencyTick = false;
	int mScreenSaverSeconds;

private:
	bool mOldInScreenSaver = false;
	bool mCurInScreenSaver = false;

	bool mInScreenSaver = false;

	OnScreenSaverBlankedState mHandler = nullptr;
};
