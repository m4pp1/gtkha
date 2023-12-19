#include "worker.h"
#include "source.h"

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

void Worker::QueueMessage(Message* newMessage)
{
	std::lock_guard<std::mutex> lock(gInstance->mMutex);

	#ifdef MESSAGE_DEBUG
	printf("QueueMesage(message %p with handler %p)\n", newMessage, newMessage->GetHandler());
	#endif

	// replace previous event if possible
	for(std::shared_ptr<Message> oldMessage : gInstance->mQueue)
	{
		if (oldMessage->GetHandler() == newMessage->GetHandler() &&
				oldMessage->ContentsCompatible(*newMessage))
		{
			// update the *data*
			#ifdef MESSAGE_DEBUG
			printf("updating old message\n");
			#endif

			Message* oldMessageData = oldMessage.get();
			*oldMessageData = *newMessage;

			return;
		}
	}

	// else queue new event
	#ifdef MESSAGE_DEBUG
	printf("queueing new message\n");
	#endif
	gInstance->mQueue.push_back(std::shared_ptr<Message>(newMessage));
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

		{
			std::lock_guard<std::mutex> lock(mMutex);

			if (mQuit)
				return;

			if (mQueue.size())
			{
				#ifdef MESSAGE_DEBUG
				printf("extracting message\n");
				#endif

				std::vector<std::shared_ptr<Message>>::iterator iter = mQueue.begin();
				message = *iter;
				mQueue.erase(iter);
			}
		}

		// do something
		if (message.get())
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
