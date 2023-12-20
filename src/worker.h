#pragma once
#include "common.h"
#include <queue>
#include <thread>
#include <mutex>
#include <memory>
#include "time.h"//#include <chrono>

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

	static void QueueMessage(Message* newMessage, float delay = 0.0f);

private:
	void ServiceQueue();

	static Worker* gInstance;

	using TClock = std::chrono::system_clock;
	struct QueuedMessage
	{
		// lol using std::chrono::system_clock::time_point causes all kinds of "-Wno-psabi" mess
		std::shared_ptr<Message> mMsg;
		clock_t mSendTime;//TClock::time_point mSendTime;
	};

	std::mutex mMutex;
	std::thread mThread;
	std::vector<QueuedMessage> mQueue;
	bool mQuit = false;
};
