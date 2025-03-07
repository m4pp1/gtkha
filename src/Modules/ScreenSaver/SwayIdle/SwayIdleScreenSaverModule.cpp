// note: at time of writing wlopm does not work when a [way]vnc session is active (eg. rpiconnect)
// spl237's suggests late in the thread here https://github.com/labwc/labwc/issues/2279
// that it's a wayvnc but, but that didn't fix it for me
#include "Modules/ScreenSaver/SwayIdle/SwayIdleScreenSaverModule.h"
#include <sys/socket.h>
#include <arpa/inet.h> // sockaddr_in
#include <unistd.h> // close()
#include <fcntl.h>
//#include "Util/Config/ConfigFile.h"
#include "Util/ChildProcess.h"

// note: needs to be registered as ScreenSaverModule (not SwayIdleScreenSaverModule), as that's the API we'll query
REGISTER_MODULE_FACTORY(SwayIdleScreenSaver, ScreenSaverModule, SwayIdleScreenSaverModule);

class Server
{
public:
	static constexpr int ListenPort = 60001;

	Server(SwayIdleScreenSaverModule* module)
		: mModule(module)
	{
		int sock = socket(AF_INET, SOCK_STREAM, /*protocol*/0);
		if (sock > 0)
		{
			mListenSocket = sock;

			sockaddr_in listen_addr = { 0 };
			listen_addr.sin_family = AF_INET;
			listen_addr.sin_addr.s_addr = /*htonl*/(INADDR_ANY);
			listen_addr.sin_port = htons(ListenPort);

			int bind_result = bind(mListenSocket, (sockaddr*)&listen_addr, sizeof(listen_addr));
			if (bind_result >= 0)
			{
				printf("SwayIdle: server listening on port %d\n", ListenPort);

				fcntl(sock, F_SETFL, O_NONBLOCK);

				int listen_result = listen(mListenSocket, /*backlog*/5);
				if (listen_result < 0)
				{
					Close();
					printf("SwayIdle: listen() failed\n");
				}
			}			
			else
			{
				Close();
				printf("SwayIdle: bind() failed\n");
			}				
		}
		else
			printf("SwayIdle: socket() failed\n");
	}
	~Server()
	{
		Close();
	}

	void Tick()
	{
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

			//printf("SwayIdle: server got %s\n", buf);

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
	int mListenSocket = -1;
};

SwayIdleScreenSaverModule* SwayIdleScreenSaverModule::mThis;

SwayIdleScreenSaverModule::SwayIdleScreenSaverModule(const ModuleSection& moduleConfig, TransientConfig& transientConfig)
	: ScreenSaverModule(moduleConfig, transientConfig)
{
	mThis = this;

	Kill();
	mServer = new Server(this);

	Exec::RegisterBang("ss_enable", Bang_EnableScreenSaver);
	Exec::RegisterBang("ss_disable", Bang_DisableScreenSaver);        
	Exec::RegisterBang("ss_is_enabled", Bang_IsScreenSaverEnabled);
	Exec::RegisterBang("ss_blanknow", Bang_BlankNow);        

	// TODO: read current setting from the config file
	Bang_EnableScreenSaver(nullptr, nullptr);

	/*while(true)
	{
		mServer->Tick();
		sleep(1);
	}*/
}

void SwayIdleScreenSaverModule::Tick()
{
	ScreenSaverModule::Tick();

	mServer->Tick();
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

	// when we come out of a 'pause during blank', we relaunch swayidle (with insta-blank, setting mManualBlanked)
	// and get a single unblank, we should ignore and skip processing or we'll break other unblank behaviour
	if (mPauseToggled)
	{
		mPauseToggled = false;
		return;
	}

	// when unblanking we need to undo what we did in Bang_BlankNow()
	if (!blanked && mManualBlanked)
	{
		mManualBlanked = false;

		if (mEnabled)
			Bang_EnableScreenSaver(nullptr, nullptr);
		else
			Bang_DisableScreenSaver(nullptr, nullptr);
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
	Bang_BlankNow(nullptr, nullptr);
}

int SwayIdleScreenSaverModule::Bang_EnableScreenSaver(const char* args, Exec::TStringArray* outStrings)
{
	mThis->Run(10);
	mThis->mEnabled = true;
	return 0;
}

int SwayIdleScreenSaverModule::Bang_DisableScreenSaver(const char* args, Exec::TStringArray* outStrings)
{
	mThis->Kill();
	mThis->mEnabled = false;
	return 0;
}

int SwayIdleScreenSaverModule::Bang_IsScreenSaverEnabled(const char* args, Exec::TStringArray* outStrings)
{
	int ret = mThis->mEnabled ? 0 : 1;
	return ret;
}

int SwayIdleScreenSaverModule::Bang_BlankNow(const char* args, Exec::TStringArray* outStrings)
{
	// either:
	// - (re)start swayidle with instant params and then maybe kill it a second later
	// - or just run: wlopm --off \*
	mThis->mManualBlanked = true;
	mThis->Run(1);
	return 0;
}

void SwayIdleScreenSaverModule::Kill()
{
	if (mSwayIdle)
	{
		delete mSwayIdle;
		//pclose(mSwayIdle); << doesn't seem to kill the task, just hangs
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

	const char* args[] = 
	{
	#if 0
		"./scripts/swayidle/run.sh",
		num,
	#elif 0
		"swayidle -w timeout 10 './scripts/swaymsg.py blanked && wlopm --off \\*' resume './scripts/swaymsg.py awake && wlopm --on \\*'",
	#else
		"swayidle",
		//"-d", // debug
		"-w",
		// stops getopt() getting confused about the subsequent --off
		"--",
		// note don't single-quote the parameters as you would normally, that's for the benefit of the initial shell
		// and it confuses the execvp() call within swayidle
		"timeout", "10", "./scripts/swayidle/swaymsg.py blanked && wlopm --off \\*", 
		       "resume", "./scripts/swayidle/swaymsg.py awake   && wlopm --on  \\*",
	#endif
		nullptr
	};

	mSwayIdle = new ChildProcess(args, nullptr);
	if (mSwayIdle)
	{
		sleep(1);
		if (!mSwayIdle->IsRunning())
		{
			printf("failed to start swayidle: !IsRunning()\n");
			exit(1);
		}
	}
	else
		printf("failed to start swayidle: new ChildProcess\n");
}
