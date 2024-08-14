#pragma once
#include "common.h"
#include <queue>
#include <thread>
#include <mutex>
#include <memory>
#include "time.h"

struct Device;
struct JsonBuf;
class  Curl;

class  MessageHandler;
struct WorkerData;

struct Message
{
	virtual ~Message();

	virtual MessageHandler* GetHandler() = 0;
	virtual bool ContentsCompatible(const Message& other) const = 0;
	virtual size_t GetSize() const = 0;
	virtual std::string Describe() const = 0;
};

class MessageHandler
{
public:
	virtual ~MessageHandler() {}

	virtual bool Worker_HandleMessage(std::shared_ptr<Message> message, WorkerData& workerData, float& outRequeueDelay) = 0; // return 'handled', false=requeue in outRequeueDelay seconds
	virtual std::string Worker_Describe() const = 0;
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

	static void Static_QueueMessage(Message* newMessage, float delay = 0.0f);
	static bool Static_HasPendingMessages();
	static bool Static_IsLoggingEnabled();

private:
	static void Static_QueueMessage(std::shared_ptr<Message> newMessage, float delay);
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
