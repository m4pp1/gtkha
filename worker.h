#pragma once
#include "common.h"
#include <queue>
#include <thread>
#include <mutex>
#include <memory>

struct Device;
class Source;

class MessageHandler;

struct Message
{
	virtual ~Message() { printf("destructing message\n"); }

	virtual MessageHandler* GetHandler() = 0;
	virtual bool ContentsCompatible(const Message& other) const = 0;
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
