// note: at time of writing wlopm does not work when a [way]vnc session is active (eg. rpiconnect)
// spl237's suggests late in the thread here https://github.com/labwc/labwc/issues/2279
// that it's a wayvnc but, but that didn't fix it for me
// to totally rule out that it is the cause of blanking problems, run directly from a shell on the device
#include "Modules/ScreenSaver/SwayIdle/SwayIdleScreenSaverModule.h"
#include <sys/socket.h>
#include <arpa/inet.h> // sockaddr_in
#include <unistd.h> // close()
#include <fcntl.h>
#include <thread>
#include <mutex>
#include "Util/ChildProcess.h"

// note: needs to be registered as ScreenSaverModule (not SwayIdleScreenSaverModule), as that's the API we'll query
REGISTER_MODULE_FACTORY(SwayIdleScreenSaver, ScreenSaverModule, SwayIdleScreenSaverModule);

// a bit on the fence if this is actually better:
// - with it enabled the select() also blocks us (though we have control over the timeout)
//   and we have to solve mutex issues for the callback anyway
// - the cooperative solution is simpler and not very restrictive anyway
//#define THREADED_SERVER

//#define DEBUG_BLANKING

#ifdef DEBUG_BLANKING
// mScreenSaverSeconds will also be overridden below
static constexpr bool DebugFakeBlanking = true;
#else
static constexpr bool DebugFakeBlanking = false;
#endif

class Server // TODO: rework this to use Util/ListenServer.h - which can support both THREADED_SERVER variants
{
public:
	static constexpr int ListenPort = 60001;
	static constexpr bool DebugIdle = false;

	Server(SwayIdleScreenSaverModule* module)
		: mModule(module)
		#ifdef THREADED_SERVER
		, mThread(&Server::ThreadFunc, this)
		#endif
	{
		int sock = socket(AF_INET, SOCK_STREAM | SOCK_CLOEXEC, /*protocol*/0);
		if (sock > 0)
		{
			mListenSocket = sock;

			// see BaseListenServer::Listen()
			const int enable = 1;
			if (setsockopt(sock, SOL_SOCKET, SO_REUSEADDR, &enable, sizeof(int)) < 0)
				perror("SwayIdle: setsockopt(SO_REUSEADDR) failed");

			// debug for socket in use: system("ss -tanp | grep 60001");

			sockaddr_in listen_addr = { 0 };
			listen_addr.sin_family = AF_INET;
			listen_addr.sin_addr.s_addr = /*htonl*/(INADDR_ANY);
			listen_addr.sin_port = htons(ListenPort);

			int bind_result = bind(mListenSocket, (sockaddr*)&listen_addr, sizeof(listen_addr));
			if (bind_result >= 0)
			{
				printf("SwayIdle: server listening on port %d\n", ListenPort);

				#ifndef THREADED_SERVER
				fcntl(sock, F_SETFL, O_NONBLOCK);
				#endif

				int listen_result = listen(mListenSocket, /*backlog*/5);
				if (listen_result < 0)
				{
					Close();
					perror("SwayIdle: listen() failed");
				}
			}
			else
			{
				Close();
				perror("SwayIdle: bind() failed"); // if this fails 'ps aux | grep swayidle' and cleanup mess (or wait for them to timeout)
			}
		}
		else
			perror("SwayIdle: socket() failed");
	}
	~Server()
	{
		#ifdef THREADED_SERVER
		printf("SwayIdle: waiting for thread to finish\n");
		mQuit = true;
		mThread.join();
		printf("SwayIdle: thread finished\n");
		#endif

		Close();
	}

	#ifndef THREADED_SERVER
	void Tick()
	{
		Poll(0, 0);
	}
	#endif

private:
	#ifdef THREADED_SERVER
	void ThreadFunc()
	{
		pthread_setname_np(pthread_self(), "SwayIdle");
		while(!mQuit)
		{
			if (DebugIdle)
				printf("SwayIdle: tick\n");

			Poll(0, 100);
		}
	}
	#endif

	void Poll(int sec, int msec)
	{
		fd_set rdfs;
		FD_ZERO(&rdfs);
		FD_SET(mListenSocket, &rdfs);

		timeval tv;
		tv.tv_sec = sec;
		tv.tv_usec = msec;

		int result = select(mListenSocket + 1, &rdfs, 0, 0, &tv);
		if (result == -1)
			printf("SwayIdle: select() failed\n");
		else if (result > 0)
			Accept();
	}

	void Accept()
	{
		if (DebugIdle)
			printf("SwayIdle: got connection\n");

		// ultimately we could persist the connection, doesn't seem worth it
		sockaddr_in client_addr;
		socklen_t client_len = sizeof(client_addr);
    	int client_sock = accept(mListenSocket, (struct sockaddr *)&client_addr, &client_len);
		if (client_sock != -1)
		{
			size_t bufsz = 256;
			char buf[bufsz + 1];
			char* write = buf;
			char* end = buf + bufsz;
			
			while(write < end)
			{
				int numLeft = end - buf;
				int numRead = recv(client_sock, write, numLeft, 0);
				if (numRead < 0 && (errno == EAGAIN || errno == EWOULDBLOCK))
					;
				else if (numRead == 0)
					break;
				write += numRead;
			}
			*write = 0;

			if (DebugIdle)
				printf("SwayIdle: server got %s\n", buf);

			// THREADED_SERVER: ideally we wouldn't call this from another thread
			if (!strcmp(buf, "blanked"))
				mModule->SetBlanked(true);
			else if (!strcmp(buf, "awake"))
				mModule->SetBlanked(false);

			close(client_sock);
		}
	}

private:
	void Close()
	{
		if (mListenSocket != -1)
		{
			close(mListenSocket);
			mListenSocket = -1;
		}
	}

	SwayIdleScreenSaverModule* mModule;

	std::thread mThread;
	bool mQuit = false;

	int mListenSocket = -1;
};

SwayIdleScreenSaverModule* SwayIdleScreenSaverModule::mThis;

SwayIdleScreenSaverModule::SwayIdleScreenSaverModule(const InitParams& initParams)
	: ScreenSaverModule(initParams)
	, mTransientConfig(initParams.mTransientConfig)
{
	mThis = this;

	Exec::RegisterBang("ss_enable", Bang_EnableScreenSaver);
	Exec::RegisterBang("ss_disable", Bang_DisableScreenSaver);        
	Exec::RegisterBang("ss_is_enabled", Bang_IsScreenSaverEnabled);
	Exec::RegisterBang("ss_blanknow", Bang_BlankNow);        
	Exec::RegisterBang("ss_unblanknow", Bang_UnblankNow);        

#ifdef DEBUG_BLANKING
	mScreenSaverSeconds = 3;
#endif
}

void SwayIdleScreenSaverModule::InitMainWindow(const InitMainWindowState& initMainWindowState)
{
	printf("SwayIdleScreenSaverModule WAYLAND_DISPLAY=%s\n", getenv("WAYLAND_DISPLAY"));

	Kill();
	mServer = new Server(this);


	bool enabled = false;
	const char* value = mTransientConfig.ReadValue("screensaver", "enabled");
	if (value && !strcmp(value, "1"))
		enabled = true;
	SetEnabled(enabled);
}

void SwayIdleScreenSaverModule::Main_Tick(float dt)
{
	ScreenSaverModule::Main_Tick(dt);

	#ifndef THREADED_SERVER
	if (!mTickServerInHighFrequencyTick)
		mServer->Tick();
	#endif
}

void SwayIdleScreenSaverModule::HighFrequencyTick()
{
	#ifndef THREADED_SERVER
	if (mTickServerInHighFrequencyTick)
		mServer->Tick();
	#endif
}

SwayIdleScreenSaverModule::~SwayIdleScreenSaverModule()
{
	/*delete mSwayIdle;*/Kill(); // if killing the .sh killed its child, i think the 'delete' would work
	delete mServer;
}

void SwayIdleScreenSaverModule::SetBlanked(bool blanked)
{
	if (blanked)
		printf("blanked\n");
	else
		printf("awake%s%s\n", (mManualBlanked?" (was manual)":""), mPauseToggled?" (pause toggled)":"");
	mBlanked = blanked;

	CallBlankedHandler(blanked);

	// when we come out of a 'pause during blank', we relaunch swayidle (with insta-blank, setting mManualBlanked)
	// and get a single unblank, we should ignore and skip processing or we'll break other unblank behaviour
	if (mPauseToggled)
	{
		mPauseToggled = false;
		return;
	}

	// when unblanking we need to undo what we did in BlankNow()
	if (!blanked && mManualBlanked)
	{
		mManualBlanked = false;
		SetEnabled(mEnabled);
	}
}

bool SwayIdleScreenSaverModule::IsBlanked()
{
	return mBlanked;
}

void SwayIdleScreenSaverModule::ForceBlank()
{
	printf("ForceBlank()\n");
	mPauseToggled = true;
	BlankNow();
}

void SwayIdleScreenSaverModule::UnblankNow()
{
#if 0 // simplest version without dependencies, works ok afaics
	// unconditionally: kill dpms
	system("wlopm --on  \\*");

	// something requested an unblank
	// if screen saver is enabled: 
	if (mEnabled)
	{
		// kill and restart it (which unblanks, then blanks on timeout)
		Run(mScreenSaverSeconds); 
	}
	// if we were manually blanked
	else if (mManualBlanked)
	{
		// just kill it (which unblanks, and user can manually blank it if they want to)
		Kill();
	}

	// unconditionally: wake input eater
	CallBlankedHandler(false);
#elif 0
	// ydotool is also an option, but requires a server instance as virtual pointer service is slow to start
	// you also need to build it from source as it's not in apt
	// - server: WAYLAND_DISPLAY=wayland-0 sudo ./ydotoold
	// - client: YDOTOOL_SOCKET=/tmp/.ydotool_socket sudo ./ydotool mousemove -x -100 -y 100
	// we'd either have to 
	// - persistently run the server. then we can trigger the client quickly (fiddly: another process to manage)
	// - run the serer in the background each time, wait for startup, send client message, kill server (laggy)
#else // this feels best to me. needs: sudo apt-get install wlrctl
	system("wlrctl pointer move 50 -70");
#endif
}

void SwayIdleScreenSaverModule::SetEnabled(bool enabled)
{
	if (enabled)
		Run(mScreenSaverSeconds);
	else
		Kill();

	mEnabled = enabled;

	mTransientConfig.SetValue("screensaver", "enabled", enabled ? "1" : "0");
}

void SwayIdleScreenSaverModule::BlankNow()
{
	// either:
	// - (re)start swayidle with instant params and then maybe kill it a second later
	// - or just run: wlopm --off \*
	mManualBlanked = true;
	Run(1);
}

void SwayIdleScreenSaverModule::Kill()
{
	if (mSwayIdle)
	{
		delete mSwayIdle;
		mSwayIdle = nullptr;
	}

	// kill any other swayidle instances, eg. created at startup
	system("killall -q swayidle");
	
	// seems to help startup case, ie. kill, wait a bit, then run
	sleep(1);
}

void SwayIdleScreenSaverModule::Run(int seconds)
{
	Kill();

	char num[256];
	sprintf(num, "%d", seconds);

	char blankCmd[256], resumeCmd[256];
	strcpy(blankCmd,  "./scripts/swayidle/client.py blanked");
	strcpy(resumeCmd, "./scripts/swayidle/client.py awake");
	if (DebugFakeBlanking == false)
	{
		strcat(blankCmd,  " && wlopm --off \\*");
		strcat(resumeCmd, " && wlopm --on  \\*");
	}

	const char* args[] = 
	{
		"swayidle",
		//"-d", // debug
		"-w",
		// stops getopt() getting confused about the subsequent --off
		"--",
		// note don't single-quote the parameters as you would normally, that's for the benefit of the initial shell
		// and it confuses the execvp() call within swayidle
		"timeout", num, blankCmd,
		      "resume", resumeCmd,
		nullptr
	};

	mSwayIdle = new ChildProcess("swayidle", args, nullptr);
	if (mSwayIdle)
	{
		if (mSwayIdle && !mSwayIdle->WaitForRunning())
		{
			printf("failed to start swayidle: !IsRunning()\n");
			exit(1);
		}
	}
	else
		printf("failed to start swayidle: new ChildProcess\n");
}
