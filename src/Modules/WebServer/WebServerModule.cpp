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
	WebListenServer(int port)
		: ManualPollListenServer(ServerName)
		, mPort(port)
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
	virtual void HandleAccept(int socket) override
	{
		const size_t BufferSize = 8192;

		char input[BufferSize];
		int numRead = read(socket, input, BufferSize - 1);
		if (numRead > 0)
		{
			input[numRead] = 0;
			printf("%s received: %s\n", ServerName, input);
		}

		const char* expectedRequest = "GET / HTTP/1"; // chrome sends "GET / HTTP/1.1"
		if (!strncmp(input, expectedRequest, strlen(expectedRequest)))
			SendBody(socket);
		else
			Send404(socket);
	}

private:
	void SendBody(int socket)
	{
		const char* body = "<html><body><h1>It's alive!</h1></body></html>";

		const size_t BufferSize = 8192;
		char output[BufferSize];
		snprintf(output, sizeof(output),
			"HTTP/1.1 200 OK\r\n"
			"Content-Type: text/html; charset=UTF-8\r\n"
			"Content-Length: %d\r\n"
			"Connection: close\r\n"
			"\r\n"
			"%s",
			strlen(body), body);

		write(socket, output, strlen(output));
	}

	void Send404(int socket)
	{
		const char* response = 
			"HTTP/1.1 404 Not Found\r\n"
			"Content-Type: text/plain\r\n"
			"Connection: close\r\n"
			"\r\n"
			"404 Not Found";

		write(socket, response, strlen(response));
	}

	static const char* ServerName;
	int mPort;
};

const char* WebListenServer::ServerName = "WebServerModule";

WebServerModule::WebServerModule(const InitParams& initParams)
	: Module(initParams)
{
	int listenPort = 80;
	
	if (const char* portStr = initParams.mModuleConfig.GetValue("port"))
		listenPort = atoi(portStr);

	mListen = new WebListenServer(listenPort);

	static constexpr float UpdateFrequency = 0.1f; // SparkFun_UpdateFrequency
	RegisterForTick(initParams.mRefreshHandler, UpdateFrequency);
}

WebServerModule::~WebServerModule()
{
	delete mListen;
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
