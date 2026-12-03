#pragma once
#include "common.h"

class ChildProcess
{
public:
	// note: list is corrupted if first param begins ~
	ChildProcess(const char** childArgs, const char* killCmd = nullptr);
	~ChildProcess();

	bool IsRunning() const;

private:
	pid_t mPID = -1;
};
