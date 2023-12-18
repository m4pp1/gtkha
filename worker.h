#pragma once
#include "common.h"
#include <queue>
#include <thread>
#include <mutex>

struct Device;
class Source;

struct QueuedEvent
{
	bool Compatible(const QueuedEvent& other) const
	{
		return 
			mSource == other.mSource &&
			mDevice == other.mDevice &&
			mEventType == other.mEventType;
	}

	Source* mSource;
	Device* mDevice;
	int mEventType;
	union { bool b; int i; float f; } mEventParam;
};

class Worker
{
public:
	Worker();
	~Worker();

	static void QueueEvent(const QueuedEvent& newEvent);

private:
	void ServiceQueue();

	static Worker* gInstance;

	std::mutex mMutex;
	std::thread mThread;
	std::vector<QueuedEvent> mQueue;
	bool mQuit = false;
};
