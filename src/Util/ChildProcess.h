#pragma once
#include "common.h"

class ChildProcess
{
public:
	ChildProcess(const char** childArgs);
	~ChildProcess();

private:
	pid_t mPID = -1;
};
