#pragma once
#include "common.h"
#include <thread>
#include <mutex>
#include <memory>
#include "time.h"

struct Message;
class  MessageHandler;
struct MessageWorkerData;

// just a struct with a virtual destructor so we can 'delete' it from MessageWorker dtor
struct MessageWorkerData
{
	virtual ~MessageWorkerData() {}
};

class MessageWorker
{
public:
	MessageWorker(MessageWorkerData* workerData, const char* threadName = nullptr);
	~MessageWorker();

	void QueueMessage(Message* newMessage, float delay = 0.0f);
	bool HasPendingMessages();

private:
	void QueueMessage(std::shared_ptr<Message> newMessage, float delay);
	void ServiceQueue();

	using TClock = std::chrono::system_clock;
	struct QueuedMessage
	{
		// lol using std::chrono::system_clock::time_point causes all kinds of "-Wno-psabi" mess
		std::shared_ptr<Message> mMsg;
		time_t mSendTime;
	};

	MessageWorkerData* mWorkerData;
	std::string mThreadName;
	std::mutex mMutex;
	std::thread mThread;
	std::vector<QueuedMessage> mQueue;
	bool mQuit;
};
