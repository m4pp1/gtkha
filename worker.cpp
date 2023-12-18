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

	printf("QueueMesage(message %p with handler %p)\n", newMessage, newMessage->GetHandler());

	// replace previous event if possible
	for(std::shared_ptr<Message> oldMessage : gInstance->mQueue)
	{
		if (oldMessage->GetHandler() == newMessage->GetHandler() &&
				oldMessage->ContentsCompatible(*newMessage))
		{
			// update the *data*
			printf("updating old message\n");
			Message* oldMessageData = oldMessage.get();
			*oldMessageData = *newMessage;

			return;
		}
	}

	// else queue new event
	printf("queueing new message\n");
	gInstance->mQueue.push_back(std::shared_ptr<Message>(newMessage));
	printf("queue complete\n");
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
				printf("extracting message\n");
				std::vector<std::shared_ptr<Message>>::iterator iter = mQueue.begin();
				message = *iter;
				mQueue.erase(iter);
			}
		}

		// do something
		if (message.get())
		{
			printf("handling message %p\n", message.get());
			MessageHandler* handler = message->GetHandler();
			printf("with handler %p\n", handler);
			assert(handler);
			handler->HandleMessage(message);
			printf("message handled\n");
		}

		// sleep
		std::this_thread::sleep_for(std::chrono::milliseconds(100));
	}
}
