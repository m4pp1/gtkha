#include "Modules/ScreenSaver/ScreenSaverModule.h"
#include <gtk/gtk.h> // bad, but InputEater was gunking up main cpp with ScreenSaver specific code
#include "Util/Config/ConfigFile.h"

// - on my pi, when clicking the touchscreen to wake, that touch is not 'swallowed'
//   so gets sent to gtk as a button click, meaning you can easily accidentally click things.
//   InputEater 'swallows' that click
// - it's unclear where the bug resides
//   - i wouldn't have guessed it's gtk fault, but the fix requires gtk specific code
//   - it doesn't seem tied to the window manager, as the bug occurs on x11 and wayfire/labwc
//   - this implies it's raspberry pi specific or a generic linux issue
namespace InputEater
{
	// options
	// - idle approach uses g_idle_add() which runs when gtk is idle, but is called constantly 
	//   so requires some kind of sleep mechanism
	// - the alternative is to create a (second) timeout hook, which is called periodically
	//   and doesn't require the manual sleep (imo, preferable, but unstable - see below)
	// results
	// - in both cases gtk manages the calls cooperatively on a single thread, i can see from
	//   adding enter/leave logging that neither happen at the same time, but despite this
	//   something about calling gtk_widget_show/hide from the second timeout handler
	//   seems to often crash the window manager a few frames after
	// - see note in Tick(), though logging also confirmed SetBlanked() is called within Tick()
	// additional
	// - the wm crashes seem confined to wayfire, while labwc seems ok.
	//   note that wayfire was still doing some blanking, so it's possible that 
	//   using SwayIdleScreenSaverModule under that (and associated wlopm calls) is a bad idea
	// - for now, i'm going to enable Timeout by default (my favourite)
	//   and accept that wayfire might be unstable
	enum class ETickMethod
	{
		None,
		Idle,
		Timeout
	};

	constexpr ETickMethod TickMethod = ETickMethod::Timeout;
	constexpr guint TimeoutMS = 100;

	ScreenSaverModule* gScreenSaverModule = nullptr;
	GtkWidget* mWindow;
	int mTimerHandle;
	gboolean Tick(gpointer data);

	void Init(ScreenSaverModule* screenSaverModule, const InitMainWindowState& initMainWindowState)
	{
		gScreenSaverModule = screenSaverModule;

		// - using GTK_WINDOW_TOPLEVEL gives reliable sizing, but we get window animation
		//   GTK_WINDOW_POPUP doesn't have animation, but needs some quirky setup
		// - using THREADED_SERVER in SwayIdleScreenSaverModule makes it more responsive, 
		//   but because our callback isn't triggered from the main thread, 
		//   calling gtk functions can break g_aplication_run()
		mWindow = initMainWindowState.mVBox;

		bool useHighFrequency = false;
		switch(TickMethod)
		{
			case ETickMethod::None:
				// relies on ScreenSaverModule::Tick() calling Server::Tick()
				// other methods rely on either of these hooks triggering HighFrequencyTick()
				break;
			case ETickMethod::Idle:
				mTimerHandle = g_idle_add(Tick, nullptr);
				useHighFrequency = true;
				break;
			case ETickMethod::Timeout:
				mTimerHandle = g_timeout_add(TimeoutMS, Tick, nullptr);
				useHighFrequency = true;
				break;
		}
		if (gScreenSaverModule && useHighFrequency)
			gScreenSaverModule->SetTickServerInHighFrequencyTick(true);
	}

	void Done()
	{
		mTimerHandle = 0;
		gScreenSaverModule = nullptr;
	}

	gboolean Tick(gpointer data)
	{
		if (!mTimerHandle)
			return false;
	
		// this can call trigger the callback registered by SetOnScreenSaverBlankedState(), which is our SetBlanked() method.
		// since this Tick() is called by gtk, the gtk calls done there are threadsafe
		// (admittedly, this is a fairly weird way of achieving this, we could just have HighFrequencyTick() return an event)
		if (gScreenSaverModule)
			gScreenSaverModule->HighFrequencyTick();

		if (TickMethod == ETickMethod::Idle)
			usleep(TimeoutMS * 1000);

		return true;
	}

	void SetBlanked(bool blanked)
	{
		printf("SetBlanked(%d)\n", blanked);
		if (mWindow)
		{
			if (blanked)
				gtk_widget_hide(mWindow);
			else
				gtk_widget_show_all(mWindow);
		}
	}
};

//
//
//

ScreenSaverModule::ScreenSaverModule(const InitParams& initParams)
	: Module(initParams)
	, mScreenSaverSeconds(10)
{
	RegisterForTick(initParams.mRefreshHandler);

	// this is reliant on all ScreenSaver modules explicitly registering as the baseclass, eg. Static_Add<ScreenSaverModule>(new T)
	if (ModuleRegistry::Static_Find<ScreenSaverModule>() != nullptr)
	{
		printf("Another screen saver module was already registered\n");
		exit(1);
	}

	// initParams.mModuleConfig will be the section for the derived type.
	// although it's a bit odd, we'd like to have a value which can be reused between screen savers
	if (const ModuleSection* baseSection = initParams.mModuleReader.GetSection("ScreenSaver"))
		if (const char* secondsStr = baseSection->GetValue("seconds"))
			if (int seconds = atoi(secondsStr))
				mScreenSaverSeconds = atoi(secondsStr);
			else
				assertm(seconds, "[ScreenSaver] seconds was 0\n");
}

void ScreenSaverModule::InitMainWindow(const InitMainWindowState& initMainWindowState)
{
	printf("sanity check on screensaver...\n"); // did you remember to run gwsl (or forward DISPLAY env in some way)
	IsBlanked();
	printf("ok\n");

	InputEater::Init(this, initMainWindowState);
	SetOnScreenSaverBlankedState(InputEater::SetBlanked);
}

void ScreenSaverModule::DestroyMainWindow()
{
	InputEater::Done();
}

void ScreenSaverModule::Main_Tick(float dt)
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
