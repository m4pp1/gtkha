#pragma once
#include "common.h"

#include <sys/socket.h>
#include <arpa/inet.h> // sockaddr_in
#include <unistd.h> // close()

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

bool client_send(const std::vector<const char*>& messages)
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
		return true;
	}

	return false;
}
