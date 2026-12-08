#pragma once
#include "common.h"

class POpenWrapper
{
public:
	static POpenWrapper *Open(const char* cmd);
	~POpenWrapper();

	// return false: pipe closed, outRet will be pclose() error code
	bool Read(std::string& line);

	// if you don't call this, the destructor will close it for you (but you'll lose the result)
	int CloseAndGetReturnCode();

private:
	POpenWrapper(FILE* pipe, int fileNo)
		: mPipe(pipe)
		, mFileNo(fileNo)
	{
	}

	FILE* mPipe;
	int mFileNo;
	bool mValid = true;
	int mRet = -1;
};
