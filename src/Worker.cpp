#include "Worker.h"
#include "Util/JsonBuf.h"
#include "Util/Curl.h"

//
//
//

//#define MESSAGE_DEBUG

Worker* Worker::gInstance;

//
//
//

Message::~Message()
{
	#ifdef MESSAGE_DEBUG
	printf("Msg %p: Destructing\n", this);
	#endif
}

//
//
//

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

void Worker::Static_QueueMessage(Message* newMessage, float delay)
{
	Static_QueueMessage(std::shared_ptr<Message>(newMessage), delay);
}

void Worker::Static_QueueMessage(std::shared_ptr<Message> newMessage, float delay)
{
	assert(gInstance);
	std::lock_guard<std::mutex> lock(gInstance->mMutex);

	assert(newMessage);
	#ifdef MESSAGE_DEBUG
	{
		MessageHandler* handler = newMessage->GetHandler();
		printf("Msg %p: QueueMesage() with handler %p (%s)\n", newMessage, handler, handler ? handler->Worker_Describe().c_str() : "null");
	}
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
			printf("Msg %p: Updating old message\n", oldMessage.get());
			#endif

			Message* oldMessageData = oldMessage.get();

			#ifdef MESSAGE_DEBUG
			Message* oldMsg = (Message*)oldMessageData;
			Message* newMsg = (Message*)newMessage.get();
			printf("Msg %p: Change %s -> %s\n", oldMsg, oldMsg->Describe().c_str(), newMsg->Describe().c_str());
			#endif

			memcpy(oldMessageData, newMessage.get(), newMessage->GetSize());

			#ifdef MESSAGE_DEBUG
			printf("Msg %p: After %s\n", oldMsg, oldMsg->Describe().c_str());

			printf("Msg %p: Queue complete (old message updated)\n", newMessage);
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
	printf("Msg %p: Queueing new message for %.02f seconds later, or next tick (at %lu)\n", newMessage, delay, sendTime);
	#endif

	QueuedMessage item;
	item.mMsg = newMessage;
	item.mSendTime = sendTime;
	gInstance->mQueue.push_back(item);

	#ifdef MESSAGE_DEBUG
	printf("Msg %p: Queue complete (added)\n", newMessage);
	#endif
}

bool Worker::Static_HasPendingMessages()
{
	std::lock_guard<std::mutex> lock(gInstance->mMutex);
	return (gInstance->mQueue.size() != 0);
}

bool Worker::Static_IsLoggingEnabled()
{
	#ifdef MESSAGE_DEBUG
	return true;
	#else
	return false;
	#endif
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
				printf("Msg: Extracting\n");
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
					printf("Msg: Waiting before send now=%lu send=%lu\n", now, iter->mSendTime);
					#endif
				}
			}
		}

		// do something
		if (handle)
		{
			MessageHandler* handler = message->GetHandler();

			#ifdef MESSAGE_DEBUG
			printf("Msg %p: Handling with handler %p (%s)\n", message.get(), handler, handler ? handler->Worker_Describe().c_str() : "null");
			#endif

			assert(handler);
			float requeueDelay = 5.0f; // any default
			bool success = handler->Worker_HandleMessage(message, workerData, requeueDelay);

			if (success)
			{
				#ifdef MESSAGE_DEBUG
				printf("Msg %p: Handled successfully\n", message.get());
				#endif
			}
			else
			{
				#ifdef MESSAGE_DEBUG
				printf("Msg %p: Handled *un*successfully, requeue for %.02f seconds time\n", message.get(), requeueDelay);
				#endif

				// note: 
				// - call QueueMessage which takes a shared_ptr<>
				// - method locks our mutex
				Static_QueueMessage(message, requeueDelay);
			}
		}
	}
}
