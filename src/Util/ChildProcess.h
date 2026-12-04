#pragma once
#include "common.h"

class ChildProcess
{
public:
	// note: list is corrupted if first param begins ~
	ChildProcess(const char* id, const char** childArgs, const char* killChildName = nullptr);
	~ChildProcess();

	bool WaitForRunning() const;
	bool IsRunning() const;

private:
	void ForkChild(const char* id, const char** childArgs);
	pid_t FindPID(const char* findName) const;

	const char* mID;
	pid_t mPID = -1;
};
