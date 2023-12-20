#include "worker.h"
#ifdef DEBUG_MESSAGE
	#define DEBUG_SOURCE_MESSAGE // assumes all messages are "SourceMessage"s, which they aren't
#endif

#ifdef DEBUG_SOURCE_MESSAGE
#include "source.h"
#endif

Worker* Worker::gInstance;

Worker::Worker()
	: mThread(&Worker::ServiceQueue, this)
{
	assert(!gInstance);
	gInstance = this;
}

Worker::~Worker()
{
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
	std::lock_guard<std::mutex> lock(gInstance->mMutex);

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

			#if DEBUG_SOURCE_MESSAGE
			SourceMessage* oldSrc = (SourceMessage*)oldMessageData;
			SourceMessage* newSrc = (SourceMessage*)newMessage;
			printf("%.02f -> %.02f\n", oldSrc->mEventParam.f, newSrc->mEventParam.f);
			#endif

			memcpy(oldMessageData, newMessage, newMessage->GetSize());

			#if DEBUG_SOURCE_MESSAGE
			printf("after %.02f\n", oldSrc->mEventParam.f);
			#endif

			return;
		}
	}

	// else queue new event
	#ifdef MESSAGE_DEBUG
	printf("queueing new message %p\n", newMessage);
	#endif
	QueuedMessage item;
	item.mMsg = std::shared_ptr<Message>(newMessage);

	//clock::time_point now = TClock::now();
	//now += std::chrono::seconds(1.0f);

	//item.mSendTime = TClock::now() + std::chrono::seconds((int)delay);
	item.mSendTime = clock() + ((float)CLOCKS_PER_SEC * delay);
	gInstance->mQueue.push_back(item);
	#ifdef MESSAGE_DEBUG
	printf("queue complete\n");
	#endif
}

void Worker::ServiceQueue()
{
	while(true)
	{
		// try to pop event from queue
		std::shared_ptr<Message> message;
		bool handle = false;

		{
			std::lock_guard<std::mutex> lock(mMutex);

			if (mQuit)
				return;

			if (mQueue.size())
			{
				#ifdef MESSAGE_DEBUG
				printf("extracting message\n");
				#endif

				std::vector<QueuedMessage>::iterator iter = mQueue.begin();
				message = iter->mMsg;
				//if (/*iter->mSendTime >= TClock::now()*/true)
				if (iter->mSendTime >= clock())
				{
					//#pragma GCC diagnostic push
					//#pragma GCC diagnostic error "-Wall" // "-Wno-psabi"
					mQueue.erase(iter);
					//#pragma GCC diagnostic pop

					handle = true;
				}
				else
				{
					// quirk: we block the whole queue until the send time
					printf("waiting before send\n");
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
			handler->HandleMessage(message);

			#ifdef MESSAGE_DEBUG
			printf("message handled\n");
			#endif
		}

		// sleep
		std::this_thread::sleep_for(std::chrono::milliseconds(100));
	}
}
