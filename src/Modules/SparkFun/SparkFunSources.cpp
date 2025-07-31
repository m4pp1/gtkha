#include "Modules/SparkFun/SparkFunSources.h"
#include "Modules/SparkFun/SparkFunModule.h"
#include "Loader/Main.h"
#include "Device/Refresh.h"
#include "Util/Profile.h"

#include <sys/socket.h>
#include <arpa/inet.h> // sockaddr_in
#include <unistd.h> // close()

#define USE_SOCKET
//#define USE_ASYNC

void ButtonScriptSource::Worker_Populate(DeviceMessageWorkerData& workerData, std::vector<Device*>& devices)
{
	std::lock_guard<std::mutex> lock(SparkFunModule::Static_GetClientMutex());

	ScriptSource::Worker_Populate(workerData, devices);
}

class TextReader : public ScriptReader
{
public:
	TextReader()
		: mBufStart(nullptr)
		, mBufEnd(nullptr)
		, mCurr(nullptr)
	{
	}

	~TextReader()
	{
		delete[] mBufStart; // we own the buffer, so free it
	}

	TextReader(const char* bufStart, const char* bufEnd)
	{
		Init(bufStart, bufEnd);
	}

	void Init(const char* bufStart, const char* bufEnd)
	{
		mBufStart = mCurr = bufStart;
		mBufEnd = bufEnd;
	}

	bool ReadLine(std::string& outString)
	{
		if (mCurr < mBufEnd)
		{
			const char* lineStart = mCurr;
			while(mCurr < mBufEnd)
			{
				if (*mCurr == '\r' || *mCurr == '\n')
					break;
				mCurr++;
			}

			size_t len = mCurr - lineStart;
			outString = std::string(lineStart, len);

			if (mCurr < mBufEnd && *mCurr == '\r')
				mCurr++;
			if (mCurr < mBufEnd && *mCurr == '\n')
				mCurr++;

			return lineStart;
		}
		else
			return false;
	}

private:
	const char* mBufStart;
	const char* mBufEnd;
	const char* mCurr;
};

ScriptReader* ButtonScriptSource::CreateScriptReader(const char* cmd)
{
	#ifdef USE_SOCKET
	constexpr int Port = 60242;
	const char* Name = "127.0.0.1";//"localhost";

	const char* stripCmd = "./scripts/sparkfun/client.py ";
	assert(!strncmp(cmd, stripCmd, strlen(stripCmd)));
	cmd += strlen(stripCmd);

	// MJPEG::Connect()
	int flags = SOCK_STREAM;
	#ifdef USE_ASYNC
	flags |= SOCK_NONBLOCK;
	#endif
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
		remote.sin_port = htons(Port);
		remote.sin_addr.s_addr = inet_addr(Name); // TODO: name resolution

retry:		
		int result = connect(sock, (sockaddr*)&remote, sizeof(remote));
		#ifdef USE_ASYNC
		if (result == -1 && errno == EINPROGRESS) // EINPROGRESS=115
		{
			usleep(1000); // spin trying to connect, tbh really it's the recv() i don't want to be blocking
			goto retry;
		}
		#endif

		if (result != -1)
		{
			// send
			send(sock, cmd, strlen(cmd), 0);

			// recv
			while(true)
			{
				int numRead = recv(sock, write, end - write, 0);
				if (numRead == -1)
				{
					#ifdef USE_ASYNC
					if (errno == EAGAIN || errno == EWOULDBLOCK)
						usleep(1000); // 1000us = 1ms
					else
					#endif
						break;
				}
				else
					write += numRead;
				
				#if !defined(USE_ASYNC)
				if (!numRead)
					break;
				#endif
			};
		}

		close(sock);

		return new TextReader(buf, write);
	}

	return nullptr;
	#else
	return ScriptSource::CreateScriptReader(cmd);
	#endif
}

//
//
//

SparkFunUILayoutNode::SparkFunUILayoutNode()
	: UILayoutNode()
{
}

SparkFunUILayoutNode::~SparkFunUILayoutNode()
{
	RefreshHandler::Static_RemoveRefreshable(this);
	delete mDevice;
}

bool SparkFunUILayoutNode::Load(const HNode* hNode, const LayoutNodeInitData& init)
{
	if (!UILayoutNode::Load(hNode, init))
		return false;

	SparkFunLayoutNodeInitData& sparkFunInit = (SparkFunLayoutNodeInitData&)init;

	// force anything which is going to do SparkFun things onto the SparkFun thread
	mDevice = CreateRefreshableDevice(this, sparkFunInit.mSourceName, hNode, init.mRefresh, SparkFunModule::SparkFun_UpdateFrequency);
	assert(mDevice); // we couldn't find our own factory, or no 'id' was specified
	return (mDevice != nullptr);
}

void SparkFunUILayoutNode::RefreshComplete(Device* sourceDevice, bool applyResults)
{
	if (!sourceDevice)
	{
		printf("SparkFunUILayoutNode::RefreshComplete() shouldn't be called from Main_Tick()\n");
		return;
	}

	#if 0 // debug: show time between calls
	if (sourceDevice->mIniID == "63")
	{
		static long lastTimeMS = GetMS();
		long startTimeMS = GetMS();

		long deltaTimeMS = (startTimeMS - lastTimeMS);
		printf("%dms since last tick\n", deltaTimeMS);

		lastTimeMS = startTimeMS;
	}
	#endif

	// properties will have already been copied afaics
	ButtonScriptDevice* buttonScriptDevice = (ButtonScriptDevice*)sourceDevice;

	const char* events = buttonScriptDevice->mEvents.Get();
	if (strlen(events))
	{
		// is an event source, eg. buttons,twists
		if (!strcmp(events, "none"))
		{
		}
		else // should really be checking for "clicked", other things can also happen
		{
			printf("%s/%s: got %s\n", mName.c_str(), sourceDevice->mName.Get(), events);

			// copy the buffer so we can corrupt it with strtok()
			FixedStringPropertyData eventsCopy(buttonScriptDevice->mEvents);
			char* nonConstEvents = const_cast<char*>(eventsCopy.Get());

			const char delimit[] = "|";
			char* state;
			for(char* token = strtok_r(nonConstEvents, delimit, &state); token; token = strtok_r(nullptr, delimit, &state))
			{
				const char* scrollPrefix = "scroll:";
				bool noisy = false;

				if (!strcmp(token, "clicked"))
				{
					const char* cmd = mClickCmd.Get();
					if (strlen(cmd))
					{
						int ret = Exec::Run(cmd, !noisy);
						if (noisy)
							printf("SparkFunUILayoutNode: clicked: %s returned %d\n", cmd, ret);
					}
				}
				else if (!strncmp(token, scrollPrefix, strlen(scrollPrefix)))
				{
					const char* param = token + strlen(scrollPrefix);
					if (noisy) printf("scroll:%s\n", param);

					if (strlen(mTwistCmd.Get()))
					{
						std::string cmd = mTwistCmd.Get();
						cmd.append(" ");
						cmd.append(param);

						int ret = Exec::Run(cmd.c_str(), !noisy);
						if (noisy)
							printf("SparkFunUILayoutNode: scroll: %s returned %d\n", cmd.c_str(), ret);
					}
				}
			}
		}
	}
	#if 0
	else
	{
		// is some other kind of source
		printf("flag:%d value:%.02f text:%s\n", buttonScriptDevice->mFlag.Get(), buttonScriptDevice->mValue.Get(), buttonScriptDevice->mText.Get());
	}
	#endif
}
