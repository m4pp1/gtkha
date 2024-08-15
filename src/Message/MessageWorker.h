#pragma once
#include "common.h"
#include <thread>
#include <mutex>
#include <memory>
#include "time.h"

struct Message;
class  MessageHandler;

class Worker
{
public:
	Worker();
	~Worker();

	void QueueMessage(Message* newMessage, float delay = 0.0f);
	bool HasPendingMessages();

	static bool Static_IsLoggingEnabled();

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

	std::mutex mMutex;
	std::thread mThread;
	std::vector<QueuedMessage> mQueue;
	bool mQuit;
};
