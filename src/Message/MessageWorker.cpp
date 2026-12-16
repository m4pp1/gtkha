#include "Message/MessageWorker.h"
#include "Message/MessageDebug.h"
#include "Message/Message.h"
#include "Message/MessageHandler.h"
#include "Util/JsonBuf.h"
#include "Util/Curl.h"

//
//
//

MessageWorker::MessageWorker(MessageWorkerData* workerData, const char* threadName)
	: mWorkerData(workerData)
	, mThreadName(threadName ? threadName : "")
	, mQuit(false)
	, mThread(&MessageWorker::ServiceQueue, this)
{
}

MessageWorker::~MessageWorker()
{
	printf("MessageWorker::~MessageWorker()\n");
	// signal worker thread to quit, and wait
	{
		std::lock_guard<std::mutex> lock(mMutex);
		mQuit = true;
	}
	mThread.join();

	if (mWorkerData)
	{
		delete mWorkerData;
		mWorkerData = nullptr;
	}
}

bool MessageWorker::QueueMessage(Message* newMessage, float delay)
{
	return QueueMessage(std::shared_ptr<Message>(newMessage), delay);
}

bool MessageWorker::QueueMessage(std::shared_ptr<Message> newMessage, float delay)
{
	std::lock_guard<std::mutex> lock(mMutex);

	assert(newMessage);
	#ifdef MESSAGE_DEBUG
	{
		MessageHandler* handler = newMessage->mHandler;
		printf("Msg %p/%p: QueueMesage() with handler %p (%s)\n", newMessage.get(), this, handler, handler ? handler->Worker_Describe().c_str() : "null");
	}
	#endif

	// replace previous event if possible
	for(QueuedMessage& item : mQueue)
	{
		std::shared_ptr<Message>& oldMessage = item.mMsg;

		if (oldMessage->mHandler == newMessage->mHandler &&
			oldMessage->ContentsCompatible(*newMessage))
		{
			// update the *data*
			#ifdef MESSAGE_DEBUG
			printf("Msg %p/%p: Updating old message\n", oldMessage.get(), this);
			#endif

			Message* oldMessageData = oldMessage.get();

			#ifdef MESSAGE_DEBUG
			Message* oldMsg = (Message*)oldMessageData;
			Message* newMsg = (Message*)newMessage.get();
			printf("Msg %p/%p: Change %s -> %s\n", oldMsg, this, oldMsg->Describe().c_str(), newMsg->Describe().c_str());
			#endif

			memcpy(oldMessageData, newMessage.get(), newMessage->GetSize());

			#ifdef MESSAGE_DEBUG
			printf("Msg %p/%p: After %s\n", oldMsg, this, oldMsg->Describe().c_str());

			printf("Msg %p/%p: Queue complete (old message updated)\n", newMessage, this);
			#endif

			return false; // a previous message was recycled and supplied message was destroyed
		}
	}

	// else queue new event
	time_t now = std::time(nullptr);
	tm next = *localtime(&now);
	next.tm_sec += delay;
	time_t sendTime = mktime(&next);

	#ifdef MESSAGE_DEBUG
	printf("Msg %p/%p: Queueing new message for %.02f seconds later, or next tick (at %lu)\n", newMessage.get(), this, delay, sendTime);
	#endif

	QueuedMessage item;
	item.mMsg = newMessage;
	item.mSendTime = sendTime;
	mQueue.push_back(item);

	#ifdef MESSAGE_DEBUG
	printf("Msg %p/%p: Queue complete (added)\n", newMessage.get(), this);
	#endif

	return true;
}

bool MessageWorker::HasPendingMessages()
{
	std::lock_guard<std::mutex> lock(mMutex);
	return (mQueue.size() != 0);
}

void MessageWorker::ServiceQueue()
{
	if (mThreadName.length())
	{
		int err = pthread_setname_np(pthread_self(), mThreadName.c_str());
		if (err)
			printf("%s: failed to set thread name: code %d\n", mThreadName.c_str(), err);
	}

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
				printf("MessageWorker thread quitting\n");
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
			MessageHandler* handler = message->mHandler;

			#ifdef MESSAGE_DEBUG
			printf("Msg %p/%p: Handling with handler %p (%s)\n", message.get(), this, handler, handler ? handler->Worker_Describe().c_str() : "null");
			#endif

			assert(handler);
			float requeueDelay = 5.0f; // any default
			bool success = handler->Worker_HandleMessage(message, mWorkerData, requeueDelay);

			if (success)
			{
				#ifdef MESSAGE_DEBUG
				printf("Msg %p/%p: Handled successfully\n", message.get(), this);
				#endif
			}
			else
			{
				#ifdef MESSAGE_DEBUG
				printf("Msg %p/%p: Handled *un*successfully, requeue for %.02f seconds time\n", message.get(), this, requeueDelay);
				#endif

				// note: 
				// - call QueueMessage which takes a shared_ptr<>
				// - method locks our mutex
				QueueMessage(message, requeueDelay);
			}
		}
	}
}
