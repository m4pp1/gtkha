/*
 * intent: contain the changes needed to interact with gtkha to this file
 * - hook everything we need
 * - establish a main thread callback via gtk.
 *   since it is on the main thread already we can avoid adding methods to 
 *   simple_handler etc, which (quite neatly) have code to do that for you
 */

#include "mappy.h"

#include <sys/types.h>
#include <sys/stat.h>
#include <fcntl.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <assert.h>
#include <unistd.h>
#include <signal.h>
#include <vector>
#include <sys/socket.h>
#include <arpa/inet.h> // sockaddr_in
#include <stdarg.h>

#include <gtk/gtk.h>

//
// Server
// from Util/ListenServer.h: ManualPollListenServer
//

class ListenServer
{
public:
	static constexpr bool DebugIdle = false;

	ListenServer(const char* debugName)
		: mName(debugName)
	{
	}

	// move this outside ctor so we can call virtual functions
	virtual bool Listen(const int listenPort)
	{
		bool ok = false;

		constexpr int protocol = 0;
		int sock = socket(AF_INET, SOCK_STREAM | SOCK_CLOEXEC, protocol);
		if (sock > 0)
		{
			mListenSocket = sock;

			sockaddr_in listen_addr = { 0 };
			listen_addr.sin_family = AF_INET;
			listen_addr.sin_addr.s_addr = /*htonl*/(INADDR_ANY);
			listen_addr.sin_port = htons(listenPort);

			int bind_result = bind(mListenSocket, (sockaddr*)&listen_addr, sizeof(listen_addr));
			if (bind_result >= 0)
			{
				printf("%s: server listening on port %d\n", mName, listenPort);

				InitSocket(sock);

				constexpr int backlog = 5;
				int listen_result = listen(mListenSocket, backlog);
				if (listen_result < 0)
				{
					Close();
					printf("%s: listen() failed\n", mName);
				}
				else
				{
					ok = true;
				}
			}			
			else
			{
				Close();
				printf("%s: bind() failed\n", mName);
			}
		}
		else
			printf("%s: socket() failed\n", mName);

		return ok;
	}

	void ManualTick()
	{
		Poll(0, 0);
	}	
	
	~ListenServer()
	{
		printf("%s: done\n", mName);
		Close();
	}

	void Log(const char* format, ...)
	{
		va_list args;
		va_start(args, format);

		char szBuffer[2048];
		vsnprintf(szBuffer, sizeof(szBuffer), format, args);

		printf("%s: %s", mName, szBuffer);

		va_end(args);
	}

protected:
	void InitSocket(int socket)
	{
		fcntl(socket, F_SETFL, O_NONBLOCK);
	}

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
			printf("%s: select() failed\n", mName);
		else if (result > 0)
			Accept();
	}

private:
	void Accept()
	{
		if (DebugIdle)
			printf("%s: got connection\n", mName);

		// ultimately we could persist the connection, doesn't seem worth it
		sockaddr_in client_addr;
		socklen_t client_len = sizeof(client_addr);
    	int client_sock = accept(mListenSocket, (struct sockaddr *)&client_addr, &client_len);
		if (client_sock != -1)
		{
			HandleAccept(client_sock);

			close(client_sock);
		}
	}

protected:
	// user derived classes implement this
	virtual void HandleAccept(int socket) = 0;

	const char* mName;

private:
	void Close()
	{
		if (mListenSocket != -1)
		{
			close(mListenSocket);
			mListenSocket = -1;
		}
	}

	int mListenSocket = -1;
};

class MyListenServer : public ListenServer
{
public:
	MyListenServer() : ListenServer("cefsimple") {}

	void InitGTK()
	{
		printf("initialize_gtk %u.%u.%u\n",
			gtk_get_major_version(), gtk_get_minor_version(), gtk_get_micro_version());
		gtk_init(0, NULL);

		const guint TimerIntervalS = 1;
		/*guint timerHandle = */g_timeout_add_seconds(TimerIntervalS, StaticCallback, this);
	}

	virtual void HandleAccept(int socket)
	{
		size_t numRead;

		Log("received connection\n");
		while(true)
		{
			// read size
			int msgSize;
			numRead = recv(socket, &msgSize, sizeof(msgSize), 0);
			if (numRead == 0)
				break; // finished
			else if (numRead != 4)
			{
				Log("failed to read message size (got %ld bytes)\n", numRead);
				return;
			}

			// read data
			char* buf = (char*)malloc(msgSize + 1);
			char* write = buf;
			char* end = buf + msgSize;
			while(true)
			{
				int numRead = recv(socket, write, end - write, 0);
				if (numRead <= 0)
					break;

				write += numRead;
			};

			if (write == end)
			{
				*end = 0;
				Log("got %s\n", buf);

				// per void RootWindowGtk::NotifyLoadURL(const std::string& url)
				if (mBrowser)
					ProcessCommand(buf);
				else
					Log("null browser\n");
			}
			else
				Log("failed reading message (got %ld bytes, expected %ld bytes)\n", write - buf, end - buf);
		}
		Log("closing connection\n");
	}

private:
	void ProcessCommand(char* cmd)
	{
		char* arg = nullptr;
		if (char* space = strchr(cmd, ' '))
		{
			*space = 0;
			arg = space + 1;
		}

		if (!strcmp(cmd, "load"))
		{
			mBrowser->GetMainFrame()->LoadURL(arg);
		}
		else if (!strcmp(cmd, "show"))
		{
			mWindow->SetTitle(mappy_get_title()); // stomp on the title so rc.xml can do its thing
			mWindow->Show();
			// TODO: set our app focussed
		}
		else if (!strcmp(cmd, "hide"))
		{
			mWindow->Hide();
		}
		else if (!strcmp(cmd, "pause"))
		{
			CefRefPtr<CefBrowserHost> host = mBrowser->GetHost();
			CefKeyEvent event;
			event.is_system_key = false;
			event.modifiers = 0;

			#if 0 // first attempt
			int native_key_code = 0xB3; // browser_window_osr_gtk.cc in KeyboardCodeFromXKeysym refd from ui/events/keycodes/keyboard_codes_posix.h
			int key_code = 0xB3; // mentions WebCore/platform/chromium/KeyboardCodes.h which also has "const int VK_MEDIA_PLAY_PAUSE = 0xB3;"
			#elif 0 // second attempt: Invalid/disabled command 33003
			int native_key_code = 0x1008ff14; // xev says this is XF86AudioPlay
			int key_code = 172; // 0xac
			#else // just send 'P' then
			int native_key_code = 0x50; // #define XK_P                             0x0050  /* U+0050 LATIN CAPITAL LETTER P */
			int key_code = 0x50; // VKEY_P = 0x50,
			#endif

			event.native_key_code = native_key_code;
			event.windows_key_code = key_code;
			event.character = event.unmodified_character = native_key_code;

			// sequence from browser_window_osr_gtk.cc
		    event.type = KEYEVENT_RAWKEYDOWN;
			host->SendKeyEvent(event);

			event.type = KEYEVENT_CHAR;
			host->SendKeyEvent(event);

			event.type = KEYEVENT_KEYUP;
			host->SendKeyEvent(event);
		}
	}

	static int StaticCallback(void* param)
	{
		MyListenServer* server = (MyListenServer*)param;
		return server->Callback();
	}

	int Callback()
	{
		Log("tick\n");
		ManualTick();

		int continueTimer = true;
		return continueTimer;
	}

public:
	CefRefPtr<CefBrowser> mBrowser;
	CefRefPtr<CefWindow> mWindow;
	CefRefPtr<SimpleHandler> mHandler;
};

MyListenServer* gServer;

void mappy_init()
{
	gServer = new MyListenServer();
	assert(gServer);
}

void mappy_modify_command_line(CefRefPtr<CefCommandLine> command_line)
{
	printf("mappy_modify_command_line\n");
	command_line->AppendSwitchWithValue("autoplay-policy", "no-user-gesture-required");
}

void mappy_set_handler(CefRefPtr<SimpleHandler> handler)
{
	printf("mappy_set_handler\n");
	gServer->mHandler = handler;
}

void mappy_set_window(CefRefPtr<CefWindow> window)
{
	printf("mappy_set_window\n");
	gServer->mWindow = window;

    if (const char16_t* customTitle = mappy_get_title())
    {
      printf("setting window title2\n");
      window->SetTitle(customTitle);
    }	
}

const char16_t* mappy_get_title()
{
	return u"gtkha browser"; // anything we can identify in rc.xml
}

void mappy_set_browser(CefRefPtr<CefBrowser> browser)
{
	printf("mappy_set_browser\n");
	gServer->mBrowser = browser;
}

void mappy_initgtk()
{
	gServer->InitGTK();
}

void mappy_listen()
{
	constexpr int ListenPort = 2600;

	bool ok = gServer->Listen(ListenPort);
	assert(ok);
}
