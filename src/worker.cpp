#include "worker.h"
#include "util/jsonbuf.h"
#include "util/curl.h"

#ifdef MESSAGE_DEBUG // TODO: DEVICE_MESSAGE_DEBUG
	#define SOURCE_MESSAGE_DEBUG // assumes all messages are "DeviceMessage"s, which they aren't
#endif

#ifdef SOURCE_MESSAGE_DEBUG
#include "sources/source.h"
#endif

Worker* Worker::gInstance;

Worker::Worker()
	: mQuit(false)
	, mThread(&Worker::ServiceQueue, this)
{
	assert(!gInstance);
	gInstance = this;
}

Worker::~Worker()
{
	printf("Worker::~Worker()\n");
	// signal worker thread to quit, and wait
	{
		std::lock_guard<std::mutex> lock(mMutex);
		mQuit = true;
	}
	mThread.join();

	assert(gInstance);
	gInstance = nullptr;
}

void Worker::QueueMessage(Message* newMessage, float delay)
{
	assert(gInstance);
	std::lock_guard<std::mutex> lock(gInstance->mMutex);

	assert(newMessage);
	#ifdef MESSAGE_DEBUG
	printf("QueueMesage(message %p with handler %p)\n", newMessage, newMessage->GetHandler());
	#endif

	// replace previous event if possible
	for(QueuedMessage& item : gInstance->mQueue)
	{
		std::shared_ptr<Message>& oldMessage = item.mMsg;

		if (oldMessage->GetHandler() == newMessage->GetHandler() &&
				oldMessage->ContentsCompatible(*newMessage))
		{
			// update the *data*
			#ifdef MESSAGE_DEBUG
			printf("updating old message %p\n", oldMessage.get());
			#endif

			Message* oldMessageData = oldMessage.get();

			#ifdef SOURCE_MESSAGE_DEBUG // TODO: replace with logging virtual methods (somehow)
			DeviceMessage* oldMsg = (DeviceMessage*)oldMessageData;
			DeviceMessage* newMsg = (DeviceMessage*)newMessage;
			printf("%.02f -> %.02f\n", oldMsg->mEventParam.f, newMsg->mEventParam.f);
			#endif

			memcpy(oldMessageData, newMessage, newMessage->GetSize());

			#ifdef SOURCE_MESSAGE_DEBUG
			printf("after %.02f\n", oldMst->mEventParam.f);
			#endif

			return;
		}
	}

	// else queue new event
	time_t now = std::time(nullptr);
	tm next = *localtime(&now);
	next.tm_sec += delay;
	time_t sendTime = mktime(&next);

	#ifdef MESSAGE_DEBUG
	printf("queueing new message %p for %.02f seconds (at %lu)\n", newMessage, delay, sendTime);
	#endif

	QueuedMessage item;
	item.mMsg = std::shared_ptr<Message>(newMessage);
	item.mSendTime = sendTime;
	gInstance->mQueue.push_back(item);

	#ifdef MESSAGE_DEBUG
	printf("queue complete\n");
	#endif
}

bool Worker::HasPendingMessages()
{
	std::lock_guard<std::mutex> lock(gInstance->mMutex);
	return (gInstance->mQueue.size() != 0);
}

void Worker::ServiceQueue()
{
	JsonBuf jsonBuf;
	Curl curl;
	WorkerData workerData(jsonBuf, curl); 

	while(true)
	{
		// sleep (moved sleep to start as we set gInstance *after* creating the thread, which i think is sometimes causing confusion)
		std::this_thread::sleep_for(std::chrono::milliseconds(100));

		// try to pop event from queue
		std::shared_ptr<Message> message;
		bool handle = false;

		{
			std::lock_guard<std::mutex> lock(mMutex);

			if (mQuit)
			{
				printf("Worker thread quitting\n");
				return;
			}

			if (mQueue.size())
			{
				#ifdef MESSAGE_DEBUG
				printf("extracting message\n");
				#endif

				std::vector<QueuedMessage>::iterator iter = mQueue.begin();
				time_t now = std::time(nullptr);
				message = iter->mMsg;
				if (now >= iter->mSendTime)
				{
					mQueue.erase(iter);

					handle = true;
				}
				else
				{
					// quirk: we block the whole queue until the send time
					#ifdef MESSAGE_DEBUG
					printf("waiting before send now=%lu send=%lu\n", now, iter->mSendTime);
					#endif
				}
			}
		}

		// do something
		if (handle)
		{
			#ifdef MESSAGE_DEBUG
			printf("handling message %p\n", message.get());
			#endif

			MessageHandler* handler = message->GetHandler();
			#ifdef MESSAGE_DEBUG
			printf("with handler %p\n", handler);
			#endif
			assert(handler);
			handler->Worker_HandleMessage(message, workerData);

			#ifdef MESSAGE_DEBUG
			printf("message handled\n");
			#endif
		}
	}
}
