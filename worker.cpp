#include "worker.h"
#include "source.h"

Worker* Worker::gInstance;

Worker::Worker()
	: mThread(&Worker::ServiceQueue, this)
{
	assert(!gInstance);
	gInstance = this;
}

Worker::~Worker()
{
	// signal worker thread to quit, and wait
	{
		std::lock_guard<std::mutex> lock(mMutex);
		mQuit = true;
	}
	mThread.join();

	assert(gInstance);
	gInstance = nullptr;
}

void Worker::QueueEvent(const QueuedEvent& newEvent)
{
	std::lock_guard<std::mutex> lock(gInstance->mMutex);

	// replace previous event if possible
	for(QueuedEvent& oldEvent : gInstance->mQueue)
	{
		if (oldEvent.Compatible(newEvent))
		{
			oldEvent = newEvent;
			return;
		}
	}

	// else queue new event
	gInstance->mQueue.push_back(newEvent);
}

void Worker::ServiceQueue()
{
	while(true)
	{
		// try to pop event from queue
		QueuedEvent event;
		bool hasEvent = false;

		{
			std::lock_guard<std::mutex> lock(mMutex);
			if (mQuit)
				return;
			if (mQueue.size())
			{
				std::vector<QueuedEvent>::iterator iter = mQueue.begin();
				event = *iter;
				mQueue.erase(iter);

				hasEvent = true;
			}
		}

		// do something
		if (hasEvent)
			event.mSource->QueueCallback(event);

		// sleep
		std::this_thread::sleep_for(std::chrono::milliseconds(100));
	}
}
