#include "Device/Refresh.h"
#include "Device/Sources/Source.h"
#include "Device/Readers/Reader.h"
#include "Device/Device.h"
#include "LiveDevice.h"
#include "Util/JsonBuf.h"

//
//
//

const float RefreshHandler::DefaultUpdateFrequency = 10.0f;

constexpr bool RefreshLogTick = false;

//
//
//

RefreshHandler* gRefreshHandler;

//
//
//

RefreshHandler::Thread::Thread(const float updateFrequency)
	: MessageHandler()
	, mFrequency(updateFrequency)
	, mSecondsSinceRefresh(1000.0f) // refresh immediately!
	, mWorker(new Worker)
{
}

RefreshHandler::Thread::~Thread()
{
	delete mWorker;
	mWorker = nullptr;
}

//
//
//

RefreshHandler::RefreshHandler()
{
	assert(gRefreshHandler == nullptr);
	gRefreshHandler = this;
}

RefreshHandler::~RefreshHandler()
{
	for(Thread* thread : mThreads)
		delete thread;
	mThreads.clear();

	assert(gRefreshHandler != nullptr);
	gRefreshHandler = nullptr;
}

RefreshHandler::Thread* RefreshHandler::FindThreadForUpdateFrequency(float updateFrequency)
{
	Thread* targetThread = nullptr;
	for(Thread* iterThread : mThreads)
		if (iterThread->mFrequency == updateFrequency)
			targetThread = iterThread;

	if (!targetThread)
	{
		targetThread = new Thread(updateFrequency);
		mThreads.push_back(targetThread);
	}

	return targetThread;
}

// it's wasteful to add a Source to multiple Threads, but as they are stateless i don't think it's a bug
void RefreshHandler::AddSourceDevice(Device* sourceDevice, Source* source, const float updateFrequency)
{
	Thread* targetThread = FindThreadForUpdateFrequency(updateFrequency);

	bool sourceAlreadyAdded = (std::find(targetThread->mSources.begin(), targetThread->mSources.end(), source) != targetThread->mSources.end());
	if (!sourceAlreadyAdded)
	{
		targetThread->mSources.push_back(source);
		source->mWorker = targetThread->mWorker;
	}

	targetThread->mAllDevices.push_back(sourceDevice);
}

void RefreshHandler::AddReaderDevice(Device* readerDevice, const float updateFrequency)
{
	Thread* targetThread = FindThreadForUpdateFrequency(updateFrequency);

	assert(
		readerDevice->mOwner->mWorker == nullptr ||
		readerDevice->mOwner->mWorker == targetThread->mWorker);
	readerDevice->mOwner->mWorker = targetThread->mWorker;
	targetThread->mReaderDevices.push_back(readerDevice);

	targetThread->mAllDevices.push_back(readerDevice);
}

/*void RefreshHandler::Queue()
{
	std::lock_guard<std::mutex> lock(mDataMutex);
	if (mData.mState == State::Idle)
		_Queue();
	else
		printf("refresh: ignored - busy\n");
}*/

void RefreshHandler::Thread::_Queue()
{
	assert(mData.mState == State::Idle);
	mData.mState = State::WaitingForThread;

	Message* message = new RefreshMessage(this);
	mWorker->QueueMessage(message);

	LiveDevice::Static_RefreshStarted(mAllDevices);
}

bool RefreshHandler::Thread::Worker_HandleMessage(std::shared_ptr<Message> message, WorkerData& workerData, float& outRequeueDelay)
{
	const RefreshMessage* refreshMessage = (const RefreshMessage*)message.get();
	
	{
		std::lock_guard<std::mutex> lock(mDataMutex);
		assert(mData.mState == State::WaitingForThread);
		mData.mState = State::BuildingResults;
	}

	std::vector<Device*> newDevices;
	for(Source* source : mSources) // TODO: read is outside a mutex lock
		source->Worker_Populate(workerData, newDevices);
	for (Device* device : mReaderDevices)
	{
		Reader* factory = (Reader*)device->mOwner;
		Device* newDevice = factory->CreateDevice(); // TODO: really this copy should have happened when we created the message
		newDevice->RefreshFrom(*device); // this changes the meaning of RefreshFrom() into a full Clone()
		factory->Worker_UpdateState(newDevice);
		newDevices.push_back(newDevice);
	}

	{
		std::lock_guard<std::mutex> lock(mDataMutex);
		mData.mNewDevices = newDevices;
		mData.mState = State::ResultsWaiting;
		mData.mValid = (mWorker->HasPendingMessages() == false); // fetch state before anything else processed
	}

	return true;
}

bool RefreshHandler::Static_Tick(const bool loggingEnabled)
{
	assert(gRefreshHandler);
	return gRefreshHandler->Tick(loggingEnabled);
}

bool RefreshHandler::Tick(const bool loggingEnabled)
{
	for(Thread* thread : mThreads)
		thread->Tick(loggingEnabled);

	return false; // TODO: remove return value, it is unused
}

bool RefreshHandler::Thread::Tick(const bool loggingEnabled)
{
	bool applyRefresh = false;

	std::lock_guard<std::mutex> lock(mDataMutex);

	if (RefreshLogTick)
		printf("Msg: Refresh Tick() frequency=%.02f state=%d\n", mFrequency, mData.mState);

	if (mData.mState == State::ResultsWaiting)
	{
		// interacting with a widget while a refresh is active means that when the refresh completes
		// it will apply a ui update changing the widget state back to data which is potentially stale.
		// we could
		// - apply filtering, skip the apply for any devices in the queue
		// - reapply the ui update when the message completes anyway (fiddly)
		// for now, we'll go for the simple option and ignore the apply, another will be along soon enough
		bool applyResults = mData.mValid;

		if (loggingEnabled)
			printf("Msg: Refresh %s\n", applyResults ? "applying" : "skip apply - messages pending");

		LiveDevice::Static_RefreshCompleted(mAllDevices, mData.mNewDevices, applyResults);

		mData.mNewDevices.clear();
		mData.mState = State::Idle;
		mSecondsSinceRefresh = 0;

		if (loggingEnabled)
			printf("Msg: Refresh applied\n");
	}
	else if (mData.mState == State::Idle)
	{
		if (++mSecondsSinceRefresh >= mFrequency)
		{
			mSecondsSinceRefresh = 0;
			_Queue();

			applyRefresh = true;
		}
	}

	return applyRefresh;
}
