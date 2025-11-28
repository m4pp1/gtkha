#include "Modules/SparkFun/SparkFunSources.h"
#include "Modules/SparkFun/SparkFunModule.h"
#include "Loader/Main.h"
#include "Device/Refresh.h"
#include "Util/Profile.h"

#include <sys/socket.h>
#include <arpa/inet.h> // sockaddr_in
#include <unistd.h> // close()

// even without any code in it takes 20ms to start up a .py file,
// so we'll replicate client.py here using the equivalent c code.
// this reduces a ~150-200ms total down to a ~15-20ms total, which decreases ui lag
#define USE_C_SOCKET

void SparkFunScriptSource::InitDeviceFromINI(SparkFunScriptDevice* device, const ConfigFileSection& section)
{
	device->mIniID = section.GetMandatoryValue("device");

	if (const char* cmd = section.GetValue("initCmd"))
		device->mInitCmd = cmd;	
}

void SparkFunScriptSource::Worker_Populate(DeviceMessageWorkerData& workerData, std::vector<Device*>& devices)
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

ScriptReader* SparkFunScriptSource::CreateScriptReader(const char* cmd)
{
	#ifdef USE_C_SOCKET
	constexpr int Port = 60242;
	const char* Name = "127.0.0.1";//"localhost"; << note: we *can't* use "localhost" as even that required name resolution

	if (!strncmp(cmd, SparkFunModule::gPythonScriptPath, strlen(SparkFunModule::gPythonScriptPath)))
	{
		cmd += strlen(SparkFunModule::gPythonScriptPath) + 1;

		// MJPEG::Connect()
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
			remote.sin_port = htons(Port);
			remote.sin_addr.s_addr = inet_addr(Name); // TODO: name resolution

			int result = connect(sock, (sockaddr*)&remote, sizeof(remote));
			if (result != -1)
			{
				// send
				send(sock, cmd, strlen(cmd), 0);

				// recv
				while(true)
				{
					int numRead = recv(sock, write, end - write, 0);
					if (numRead <= 0)
						break;

					write += numRead;
				};
			}

			close(sock);

			return new TextReader(buf, write);
		}

		return nullptr;
	}
	#endif

	return ScriptSource::CreateScriptReader(cmd);
}

//
//
//

#if 0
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
	SparkFunScriptDevice* buttonScriptDevice = (SparkFunScriptDevice*)sourceDevice;
	Static_ParseEvents(mName.c_str(), buttonScriptDevice, mClickCmd.Get(), mTwistCmd.Get());
}
	
void SparkFunUILayoutNode::Static_ParseEvents(const char* nodeName, SparkFunScriptDevice* buttonScriptDevice, const char* clickCmd, const char* twistCmd)
{
	const char* events = buttonScriptDevice->mEvents.Get();
	if (strlen(events))
	{
		// is an event source, eg. buttons,twists
		if (!strcmp(events, "none"))
		{
		}
		else // should really be checking for "clicked", other things can also happen
		{
			printf("%s/%s: got %s\n", nodeName, buttonScriptDevice->mName.Get(), events);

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
					const char* cmd = clickCmd;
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

					if (strlen(twistCmd))
					{
						std::string cmd = twistCmd;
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
#endif
