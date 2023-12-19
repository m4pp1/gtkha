#pragma once
#include "common.h"
#include <queue>
#include <thread>
#include <mutex>
#include <memory>

//#define MESSAGE_DEBUG

struct Device;
class Source;

class MessageHandler;

struct Message
{
	virtual ~Message()
	{
		#ifdef MESSAGE_DEBUG
		printf("destructing message %p\n", this);
		#endif
	}

	virtual MessageHandler* GetHandler() = 0;
	virtual bool ContentsCompatible(const Message& other) const = 0;
	virtual size_t GetSize() const = 0;
};

class MessageHandler
{
public:
	virtual bool HandleMessage(std::shared_ptr<Message> message) = 0;
};

class Worker
{
public:
	Worker();
	~Worker();

	static void QueueMessage(Message* newMessage);

private:
	void ServiceQueue();

	static Worker* gInstance;

	std::mutex mMutex;
	std::thread mThread;
	std::vector<std::shared_ptr<Message>> mQueue;
	bool mQuit = false;
};
