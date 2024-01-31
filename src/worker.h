#pragma once
#include "common.h"
#include <queue>
#include <thread>
#include <mutex>
#include <memory>
#include "time.h"

#define MESSAGE_DEBUG

struct Device;
struct JsonBuf;
class  Curl;

class  MessageHandler;
struct WorkerData;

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
	virtual std::string Describe() const = 0;
};

class MessageHandler
{
public:
	virtual bool Worker_HandleMessage(std::shared_ptr<Message> message, WorkerData& workerData) = 0;
};

struct WorkerData
{
	WorkerData(JsonBuf& jsonBuf, Curl& curl)
		: mJsonBuf(jsonBuf)
		, mCurl(curl)
	{
	}

	JsonBuf& mJsonBuf;
	Curl& mCurl;
};

class Worker
{
public:
	Worker();
	~Worker();

	static void QueueMessage(Message* newMessage, float delay = 0.0f);
	static bool HasPendingMessages();

private:
	void ServiceQueue();

	static Worker* gInstance;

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
