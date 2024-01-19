#include "device/refresh.h"
#include "device/sources/source.h"
#include "device/readers/reader.h"
#include "device/device.h"
#include "uidevice.h" // use gEnabledDevices[] directly, bit weird
#include "util/jsonbuf.h"

#ifdef MESSAGE_DEBUG
	#define QUEUE_MESSAGE_DEBUG
#endif

constexpr bool RefreshLogTick = false;

//
//
//

RefreshHandler gRefreshHandler;

//
//
//

MessageHandler* RefreshMessage::GetHandler()
{
	return &gRefreshHandler;
}

//
//
//

RefreshHandler::RefreshHandler()
{
	#ifdef LAZY_START
	mSecondsSinceRefresh = 1000.0f; // refresh immediately!
	#endif
}

void RefreshHandler::Queue()
{
	std::lock_guard<std::mutex> lock(mDataMutex);
	if (mData.mState == State::Idle)
		_Queue();
	else
		printf("refresh: ignored - busy\n");
}

void RefreshHandler::_Queue()
{
	assert(mData.mState == State::Idle);
	mData.mState = State::WaitingForThread;

	#ifdef QUEUE_MESSAGE_DEBUG
	printf("refresh: queued\n");
	#endif

	Worker::QueueMessage(new RefreshMessage);

	UIDevice::Static_RefreshStarted();
}

bool RefreshHandler::Worker_HandleMessage(std::shared_ptr<Message> message, WorkerData& workerData)
{
	const RefreshMessage* refreshMessage = (const RefreshMessage*)message.get();
	
	{
		std::lock_guard<std::mutex> lock(mDataMutex);
		assert(mData.mState == State::WaitingForThread);
		mData.mState = State::BuildingResults;
	}

	#ifdef QUEUE_MESSAGE_DEBUG
	printf("refresh: started\n");
	#endif

	std::vector<Device*> newDevices;
	for(Source* source : *mSources) // TODO: read is outside a mutex lock
		source->Worker_Populate(workerData, newDevices);
	for (ReaderDevice* device : mReaderDevices)
	{
		Reader* factory = (Reader*)device->mHandler;
		ReaderDevice* newDevice = (ReaderDevice*)factory->CreateDevice(); // TODO: really this copy should have happened when we created the message
		newDevice->mHandler = factory;
		newDevice->RefreshFrom(*device); // this changes the meaning of RefreshFrom() into a full Clone()
		factory->Worker_UpdateState(newDevice);
		newDevices.push_back(newDevice);
	}

	{
		std::lock_guard<std::mutex> lock(mDataMutex);
		mData.mNewDevices = newDevices;
		mData.mState = State::ResultsWaiting;
		mData.mValid = (Worker::HasPendingMessages() == false); // fetch state before anything else processed
	}

	#ifdef QUEUE_MESSAGE_DEBUG
	printf("refresh: finished\n");
	#endif

	return true;
}

// called once per second
bool RefreshHandler::Tick()
{
	bool applyRefresh = false;

	std::lock_guard<std::mutex> lock(mDataMutex);

	if (RefreshLogTick)
		printf("refresh: Tick() state=%d\n", mData.mState);

	if (mData.mState == State::ResultsWaiting)
	{
		// interacting with a widget while a refresh is active means that when the refresh completes
		// it will apply a ui update changing the widget state back to data which is potentially stale.
		// we could
		// - apply filtering, skip the apply for any devices in the queue
		// - reapply the ui update when the message completes anyway (fiddly)
		// for now, we'll go for the simple option and ignore the apply, another will be along soon enough
		bool applyResults = mData.mValid;

		#ifdef QUEUE_MESSAGE_DEBUG
		printf("refresh: %s\n", applyResults ? "applying" : "skip apply - messages pending");
		#endif

		UIDevice::Static_RefreshCompleted(mData.mNewDevices, applyResults);

		mData.mNewDevices.clear();
		mData.mState = State::Idle;
		mSecondsSinceRefresh = 0;

		#ifdef QUEUE_MESSAGE_DEBUG
		printf("refresh: applied\n");
		#endif
	}
	else if (mData.mState == State::Idle)
	{
		if (++mSecondsSinceRefresh >= 10.0f)
		{
			mSecondsSinceRefresh = 0;
			_Queue();

			applyRefresh = true;
		}
	}

	return applyRefresh;
}
