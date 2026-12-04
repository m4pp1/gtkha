// adapted from SwayIdleScreenSaverModule, which i'm not currently using

#pragma once
#include "common.h"
#include <sys/socket.h>
#include <arpa/inet.h> // sockaddr_in
#include <unistd.h> // close()
#include <fcntl.h>
#include <thread>
#include <mutex>
#include <stdarg.h>

class BaseListenServer
{
public:
	static constexpr bool DebugIdle = false;

	BaseListenServer(const char* debugName)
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

			// stops sockets getting stuck in TIME_WAIT in "netstat -putan"
			const int enable = 1;
			if (setsockopt(sock, SOL_SOCKET, SO_REUSEADDR, &enable, sizeof(int)) < 0)
				printf("setsockopt(SO_REUSEADDR) failed");
			
			sockaddr_in listen_addr = { 0 };
			listen_addr.sin_family = AF_INET;
			listen_addr.sin_addr.s_addr = /*htonl*/(INADDR_ANY);
			listen_addr.sin_port = htons(listenPort);

			int bind_result = bind(mListenSocket, (sockaddr*)&listen_addr, sizeof(listen_addr));
			if (bind_result >= 0)
			{
				ListenLog("server listening on port %d\n", listenPort);

				InitSocket(sock);

				constexpr int backlog = 5;
				int listen_result = listen(mListenSocket, backlog);
				if (listen_result < 0)
				{
					Close();
					ListenLog("listen() failed\n");
				}
				else
				{
					ok = true;
				}
			}			
			else
			{
				Close();
				ListenLog("bind() failed\n");
			}
		}
		else
			ListenLog("socket() failed\n");

		return ok;
	}
	
	~BaseListenServer()
	{
		Close();
	}

protected:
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
			ListenLog("select() failed\n");
		else if (result > 0)
			Accept();
	}

private:
	void Accept()
	{
		if (DebugIdle)
			ListenLog("got connection\n");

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
	// internal: implement in Threaded/ManualPolled
	virtual void InitSocket(int socket) = 0;

	// user derived classes implement this
	virtual void HandleAccept(int socket) = 0;

	void ListenLog(const char* format, ...)
	{
		va_list args;
		va_start(args, format);

		char szBuffer[2048];
		vsnprintf(szBuffer, sizeof(szBuffer), format, args);

		printf("%s: %s", mName.c_str(), szBuffer);

		va_end(args);
	}

	std::string mName;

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

// a bit on the fence if this is actually better:
// - here, the select() also blocks us (though we have control over the timeout)
//   and we have to solve mutex issues for the callback anyway
// - the cooperative solution is simpler and not very restrictive anyway
class ThreadedListenServer : public BaseListenServer
{
public:
	ThreadedListenServer(const char* debugName)
		: BaseListenServer(debugName)
		, mThread(&ThreadedListenServer::ThreadFunc, this)
	{
	}

	~ThreadedListenServer()
	{
		ListenLog("waiting for thread to finish\n");
		mQuit = true;
		mThread.join();
		ListenLog("thread finished\n");
	}

protected:
	virtual void InitSocket(int socket) override
	{
	}

	void ThreadFunc()
	{
		pthread_setname_np(pthread_self(), mName.c_str());
		while(!mQuit)
		{
			if (DebugIdle)
				ListenLog("tick\n");

			Poll(0, 100);
		}
	}

	private:
	std::thread mThread;
	bool mQuit = false;
};

// requires manual Tick()
class ManualPollListenServer : public BaseListenServer
{
public:
	ManualPollListenServer(const char* debugName)
		: BaseListenServer(debugName)
	{
	}

	void ManualTick()
	{
		Poll(0, 0);
	}

protected:
	virtual void InitSocket(int socket) override
	{
		fcntl(socket, F_SETFL, O_NONBLOCK);
	}
};
