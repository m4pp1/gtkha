#include "Modules/ScreenSaver/ScreenSaver.h"

void ScreenSaverModule::InitMainWindow(GtkWindow* window)
{
	printf("sanity check on screensaver...\n"); // did you remember to run gwsl (or forward DISPLAY env in some way)
	unsigned long idleTime;
	IsActive(idleTime);
	printf("ok\n");
}

void ScreenSaverModule::Tick()
{
	unsigned long idleTime; // TODO: lol doesn't seem to be used?!
	mCurInScreenSaver = IsActive(idleTime);

	mInScreenSaver = mCurInScreenSaver || mOldInScreenSaver;

	mOldInScreenSaver = mCurInScreenSaver;
}

void ScreenSaverModule::PausePressed()
{
	// if we're in the screen saver this tick (second)
	// or (more usefully for this case) we've left the screen saver within the last tick
	if (mInScreenSaver)
	{
		Activate();
	}
}
