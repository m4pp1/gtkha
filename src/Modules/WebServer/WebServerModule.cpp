// this is pretty similar to SocketListenModule, but as it actually does some send/receive
// and probably we want to be able to plug things into it, i figure it deserves its own module
//
// cute ref:
// https://dev.to/jeffreythecoder/how-i-built-a-simple-http-server-from-scratch-using-c-739

#include "Modules/WebServer/WebServerModule.h"
#include "Util/Config/ConfigFile.h"
#include "Util/ListenServer.h"
#include "Util/Exec.h"

REGISTER_MODULE_FACTORY(WebServer, WebServerModule, WebServerModule);

class WebListenServer : public ManualPollListenServer
{
public:
	WebListenServer(int port, const std::vector<WebHook*>& hooks)
		: ManualPollListenServer(ServerName)
		, mPort(port)
		, mHooks(hooks)
	{
	}

	bool NoisyListenOnPort()
	{
		bool ok = Listen(mPort);

		if (!ok)
			printf("%s: listen on port %d failed\n", ServerName, mPort);
		else
			printf("%s: listening on port %d...\n", ServerName, mPort);

		return ok;
	}

protected:
	virtual void InitSocket(int socket) override
	{
		// anything we do happen on the main listen socket
		ManualPollListenServer::InitSocket(socket);
	}

	virtual void HandleAccept(int socket) override
	{
		const size_t BufferSize = 8192;

		printf("%s HandleAccept() START\n", ServerName);

		// anything we do here happens on the socket we get back from accept()
		//fcntl(socket, F_SETFL, O_NONBLOCK);
		struct timeval tv;
		tv.tv_sec = 0;
		tv.tv_usec = 500;
		int err = setsockopt(socket, SOL_SOCKET, SO_RCVTIMEO, (const char*)&tv, sizeof(tv));		
		if (err == -1)
		{
			perror("setsockopt failed");
			return;
		}

		char input[BufferSize];
		bool ok = false;
		bool send = false;

		int numRead = read(socket, input, BufferSize - 1);
		int error = 0;
		if (numRead > 0)
		{
			input[numRead] = 0;
			printf("%s received: %s\n", ServerName, input);

			// chrome sends "GET / HTTP/1.1"
			const char* expectStart = "GET /";
			const char* expectEnd = "HTTP/1"; 
			if (!strncmp(input, expectStart, strlen(expectStart)))
			{
				char* param = input + strlen(expectStart);
				char* space = strchr(param, ' ');
				if (space)
				{
					*space = 0;
					if (!strncmp(space + 1, expectEnd, strlen(expectEnd)))
					{
						printf("parsed url: %s\n", param);

						if (!strcmp(param, ""))
						{
							ok = true;
						}
						else
						{
							for(WebHook* hook : mHooks)
								if (hook->Respond(param))
									ok = true;
						}
					}
				}
			}

			send = true;
		}
		else
		{
			error = errno;
			if (error == EAGAIN || error == EWOULDBLOCK)
			{
				// google says: this is the browser trying to use parallel connections:
				// just abort, don't send anything
			}
			else
			{
				// otherwise we will report
				perror("read failed");
			}
		}

		if (send)
		{
			if (ok)
				SendBody(socket);
			else
				Send404(socket);
		}

		printf("%s HandleAccept() END numRead=%d errno=%d ok=%d\n", ServerName, numRead, error, ok);
	}

private:
	void SendBody(int socket)
	{
		const size_t BufferSize = 8192;

		std::string body;
		body = "<html><body>";
		body += "<h1>It's alive!</h1>\n";
		for(const WebHook* hook : mHooks)
			body += hook->Inject();
		body += "</body></html>";

		char output[BufferSize];
		snprintf(output, sizeof(output),
			"HTTP/1.1 200 OK\r\n"
			"Content-Type: text/html; charset=UTF-8\r\n"
			"Content-Length: %d\r\n"
			//"Connection: close\r\n"
			"\r\n"
			"%s",
			body.length(), body.c_str());

		int err = write(socket, output, strlen(output));
		if (err < 0)
			perror("write failed");
	}

	void Send404(int socket)
	{
		const char* response = 
			"HTTP/1.1 404 Not Found\r\n"
			"Content-Type: text/plain\r\n"
			//"Connection: close\r\n"
			"\r\n"
			"404 Not Found";

		int err = write(socket, response, strlen(response));
		if (err < 0)
			perror("write failed");
	}

	static const char* ServerName;
	int mPort;
	const std::vector<WebHook*>& mHooks;
};

const char* WebListenServer::ServerName = "WebServerModule";

WebServerModule::WebServerModule(const InitParams& initParams)
	: Module(initParams)
{
	int listenPort = 80;
	
	if (const char* portStr = initParams.mModuleConfig.GetValue("port"))
		listenPort = atoi(portStr);

	mListen = new WebListenServer(listenPort, mHooks);

	static constexpr float UpdateFrequency = 0.1f; // SparkFun_UpdateFrequency
	RegisterForTick(initParams.mRefreshHandler, UpdateFrequency);
}

WebServerModule::~WebServerModule()
{
	delete mListen;
	mHooks.clear();
}

void WebServerModule::InitMainWindow(const InitMainWindowState& initMainWindowState)
{
	if (!mListen->NoisyListenOnPort())
	{
		delete mListen;
		mListen = nullptr;
	}
}

void WebServerModule::Main_Tick()
{
	if (mListen)
		mListen->ManualTick();
}

void WebServerModule::RegisterHook(WebHook* hook)
{
	std::vector<WebHook*>::iterator iter = std::find(mHooks.begin(), mHooks.end(), hook);
	if (iter == mHooks.end())
		mHooks.push_back(hook);
	else
		assert(false);
}

/* we don't have good destruction order yet
void WebServerModule::UnregisterHook(WebHook* hook)
{
	std::vector<WebHook*>::iterator iter = std::find(mHooks.begin(), mHooks.end(), hook);
	if (iter == mHooks.end())
		assert(false);
	else
		mHooks.erase(iter);
}*/
