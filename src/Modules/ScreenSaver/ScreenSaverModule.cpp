#include "Modules/ScreenSaver/ScreenSaverModule.h"

ScreenSaverModule::ScreenSaverModule(const ModuleSection& moduleConfig, TransientConfig& transientConfig, const SecretsReader& secretsConfig)
	: Module(moduleConfig, transientConfig, secretsConfig)
{
	// this is reliant on all ScreenSaver modules explicitly registering as the baseclass, eg. Static_Add<ScreenSaverModule>(new T)
	if (ModuleRegistry::Static_Find<ScreenSaverModule>() != nullptr)
	{
		printf("Another screen saver module was already registered\n");
		exit(1);
	}
}

void ScreenSaverModule::InitMainWindow(const InitMainWindowState& initMainWindowState)
{
	printf("sanity check on screensaver...\n"); // did you remember to run gwsl (or forward DISPLAY env in some way)
	IsBlanked();
	printf("ok\n");
}

void ScreenSaverModule::Tick()
{
	mCurInScreenSaver = IsBlanked();

	mInScreenSaver = mCurInScreenSaver || mOldInScreenSaver;

	mOldInScreenSaver = mCurInScreenSaver;
}

void ScreenSaverModule::PauseToggled()
{
	// if we're in the screen saver this tick (second)
	// or (more usefully for this case) we've left the screen saver within the last tick
	if (mInScreenSaver)
	{
		ForceBlank();
	}
}

void ScreenSaverModule::CallBlankedHandler(bool blanked)
{
	if (mHandler)
		(*mHandler)(blanked);
}
