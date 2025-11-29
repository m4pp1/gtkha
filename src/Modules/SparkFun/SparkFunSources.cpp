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
	std::lock_guard<std::recursive_mutex> lock(SparkFunModule::Static_GetClientMutex());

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
