#include "Util/POpenWrapper.h"
#include <fcntl.h>
#include <unistd.h>

POpenWrapper* POpenWrapper::Open(const char* cmd)
{
	// popen: https://stackoverflow.com/a/1736861
	FILE* pipe = popen(cmd, "r");
	if (pipe != nullptr)
	{
		int fileNo = fileno(pipe);
		fcntl(fileNo, F_SETFL, O_NONBLOCK);	

		return new POpenWrapper(pipe, fileNo);
	}

	//printf("popen(%s) failed with %s\n", cmd, strerror(errno));
	return nullptr;
}

POpenWrapper::~POpenWrapper()
{
	CloseAndGetReturnCode();
}

bool POpenWrapper::Read(std::string& line)
{
	bool ok = true;
	line.clear();

	if (mPipe && mValid)
	{
		const size_t LineBufferChars = 256;
		char buf[LineBufferChars + 1];

		ssize_t r = read(mFileNo, buf, LineBufferChars);
		if (r == -1 && errno == EAGAIN)
		{
			// no data
			//printf("no data\n");
		}
		else if (r > 0)
		{
			// data
			buf[r] = 0;
			line = buf;
		}
		else
		{
			// pipe closed
			mValid = false;
			ok = false;
		}
	}
	else
		ok = false;

	return ok;
}

int POpenWrapper::CloseAndGetReturnCode()
{
	int ret = 0;
	if (mPipe)
	{
		ret = WEXITSTATUS(pclose(mPipe));
		mPipe = nullptr;
	}
	return ret;
}
