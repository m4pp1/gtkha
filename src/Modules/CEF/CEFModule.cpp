#include "Modules/CEF/CEFModule.h"
#include "Loader/Main.h"
#include "Util/Defines.h"
#include "Util/ChildProcess.h"

#include <sys/socket.h>
#include <arpa/inet.h> // sockaddr_in
#include <unistd.h> // close()

#include <gtk/gtk.h>

REGISTER_MODULE_FACTORY(CEFBrowser, CEFBrowserModule, CEFBrowserModule);

REGISTER_DEFINE(USE_CEF)

GtkWindow* gWindow;

//
// Client
// from SparkFunScriptSource
//

class Connect
{
public:
	Connect(const bool noisy)
	{
		constexpr int ListenPort = 2600;
		const char* ServerIP = "127.0.0.1";

		int flags = SOCK_STREAM;
		mSocket = socket(AF_INET, flags, 0);
		if (mSocket != -1)
		{
			// alloc
			constexpr size_t BufSz = 32768;
			char* buf = new char[BufSz];
			char* end = buf + BufSz;
			char* write = buf;

			sockaddr_in remote;
			remote.sin_family = AF_INET;
			remote.sin_port = htons(ListenPort);
			remote.sin_addr.s_addr = inet_addr(ServerIP); // TODO: name resolution

			int result = connect(mSocket, (sockaddr*)&remote, sizeof(remote));
			if (result != -1)
				mOk = true;
			else
			{
				if (noisy)
					printf("CEFModule: connect() failed\n");

				close(mSocket);
			}
		}
		else if (noisy) 
			printf("CEFModule: socket() failed\n");
	}
	~Connect()
	{
		if (mSocket != -1)
			close(mSocket);
	}

	bool Ok() const { return mOk; }
	int GetSocket() const { return mSocket; }

private:
	int mSocket = -1;
	bool mOk = false;
};

bool client_server_exists()
{
	Connect c(false);
	return c.Ok();
}

void client_send(const std::vector<const char*>& messages)
{
	Connect c(true);
	if (c.Ok())
	{
		int sock = c.GetSocket();

		for(const char* cmd : messages)
		{
			printf("client: sending %s\n", cmd);

			// send size
			int msgSize = strlen(cmd);
			send(sock, &msgSize, sizeof(msgSize), 0);

			// send data
			send(sock, cmd, strlen(cmd), 0);
		}

		printf("client: closing socket\n");
	}
}

CEFBrowserModule::CEFBrowserModule(const InitParams& initParams)
	: Module(initParams)
{
	RegisterForTick(initParams.mRefreshHandler);
}

void CEFBrowserModule::InitMainWindow(const InitMainWindowState& initMainWindowState)
{
	gWindow = initMainWindowState.mWindow;

	mStackLayoutNode = (StackLayoutNode*)Main_Search("stack");
	mStackLayoutNode->RegisterPageChangedCallback(this);
	mHostLayoutNode = Main_Search("browserhost");
	printf("%p, %p\n", mStackLayoutNode, mHostLayoutNode);

	Exec::RegisterBang("browser_loadurl", Static_Bang_LoadURL);
}

void CEFBrowserModule::Main_Tick()
{
	if (mWaitingForServer)
	{
		printf("CEFBrowserModule: waiting for server to start\n");
		if (client_server_exists())
		{
			gtk_window_present(GTK_WINDOW(gWindow));
			mWaitingForServer = false;
		}
	}
}

void CEFBrowserModule::DestroyMainWindow()
{
	delete mChildProcess;
	mChildProcess = nullptr;
}

int CEFBrowserModule::Static_Bang_LoadURL(const char* args, Exec::TStringArray* outStrings)
{
	ModuleRegistry::Static_FindRef<CEFBrowserModule>().Bang_LoadURL(args);
	return 0;
}

void CEFBrowserModule::Bang_LoadURL(const char* args)
{
	printf("loadurl\n");

	std::vector<const char*> messages;
	std::string cmd("load ");
	cmd.append(args);

	messages.push_back(cmd.c_str());
	client_send(messages);
}

void CEFBrowserModule::OnPageChanged(LayoutNode* oldChild, LayoutNode* newChild)
{
	printf("CEFBrowserModule::OnPageChanged()\n");

	assert(oldChild != newChild);

	if (newChild && newChild->ContainsChild(mHostLayoutNode))
	{
		printf("CEFBrowserModule show\n");

		if (!client_server_exists())
		{
			printf("starting server\n");

			const char* args[] = 
			{
				"./ext/cef/build/cefsimple/Debug/cefsimple",
				nullptr
			};
			mChildProcess = new ChildProcess(args, nullptr);
			mWaitingForServer = true;
		}
		else
		{
			std::vector<const char*> messages;
			messages.push_back("show");
			client_send(messages);
		}

	}
	else if (oldChild && oldChild->ContainsChild(mHostLayoutNode))
	{
		printf("CEFBrowserModule hide\n");

		std::vector<const char*> messages;
		messages.push_back("hide");
		client_send(messages);
	}
}

void CEFBrowserModule::PauseToggled()
{
	printf("CEFBrowserModule::PauseToggled()\n");

	std::vector<const char*> messages;
	messages.push_back("pause");
	client_send(messages);
}
