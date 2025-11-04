#include "Modules/CEF/CEFModule.h"
#include "Loader/Main.h"
#include "Util/Defines.h"

#include <sys/socket.h>
#include <arpa/inet.h> // sockaddr_in
#include <unistd.h> // close()

REGISTER_MODULE_FACTORY(CEFBrowser, CEFBrowserModule, CEFBrowserModule);

REGISTER_DEFINE(USE_CEF)

//
// Client
// from SparkFunScriptSource
//

void client(const std::vector<const char*>& messages)
{
	constexpr int ListenPort = 2600;
	const char* ServerIP = "127.0.0.1";

	int flags = SOCK_STREAM;
	int sock = socket(AF_INET, flags, 0);
	if (sock != -1)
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

		int result = connect(sock, (sockaddr*)&remote, sizeof(remote));
		if (result != -1)
		{
			// send
			for(const char* cmd : messages)
			{
				printf("client: sending %s\n", cmd);

				// send size
				int msgSize = strlen(cmd);
				send(sock, &msgSize, sizeof(msgSize), 0);

				// send data
				send(sock, cmd, strlen(cmd), 0);
			}

			#if 0
			// recv
			while(true)
			{
				int numRead = recv(sock, write, end - write, 0);
				if (numRead <= 0)
					break;

				write += numRead;
			};
			#endif
		}
		else
			printf("client: connect(%s) failed\n", ServerIP);

		close(sock);
	}
	else
		printf("client: socket() failed\n");
}

CEFBrowserModule::CEFBrowserModule(const InitParams& initParams)
	: Module(initParams)
{
}

CEFBrowserModule::~CEFBrowserModule()
{
	// TODO: stop browser
}

void CEFBrowserModule::InitMainWindow(const InitMainWindowState& initMainWindowState)
{
	mStackLayoutNode = (StackLayoutNode*)Main_Search("stack");
	mStackLayoutNode->RegisterPageChangedCallback(this);
	mHostLayoutNode = Main_Search("browserhost");
	printf("%p, %p\n", mStackLayoutNode, mHostLayoutNode);

	Exec::RegisterBang("browser_loadurl", Static_Bang_LoadURL);

	// TODO: start browser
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
	client(messages);
}

void CEFBrowserModule::OnPageChanged(LayoutNode* oldChild, LayoutNode* newChild)
{
	printf("CEFBrowserModule::OnPageChanged()\n");

	assert(oldChild != newChild);

	if (newChild && newChild->ContainsChild(mHostLayoutNode))
	{
		std::vector<const char*> messages;
		messages.push_back("show");
		client(messages);

		printf("show\n");
	}
	else if (oldChild && oldChild->ContainsChild(mHostLayoutNode))
	{
		std::vector<const char*> messages;
		messages.push_back("hide");
		client(messages);

		printf("hide\n");
	}
}
