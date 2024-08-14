#include "Device/Refresh.h"
#include "Device/Sources/Source.h"
#include "Device/Readers/Reader.h"
#include "Device/Device.h"
#include "LiveDevice.h"
#include "Util/JsonBuf.h"

constexpr bool RefreshLogTick = false;

//
//
//

RefreshHandler* gRefreshHandler;

//
//
//

MessageHandler* RefreshMessage::GetHandler()
{
	// TODO: RefreshMessage should store its handler in a member, rather than relying on a global
	// we can then set this when we queue the message and have a handler per worker
	assert(gRefreshHandler);
	return gRefreshHandler;
}

//
//
//

RefreshHandler::RefreshHandler()
	: mSecondsSinceRefresh(1000.0f) // refresh immediately!
	, mWorker(new Worker)
{
	assert(gRefreshHandler == nullptr);
	gRefreshHandler = this;
}

RefreshHandler::~RefreshHandler()
{
	delete mWorker;
	mWorker = nullptr;

	assert(gRefreshHandler != nullptr);
	gRefreshHandler = nullptr;
}

void RefreshHandler::AddSource(Source* source)
{
	bool sourceAlreadyAdded = (std::find(mSources.begin(), mSources.end(), source) != mSources.end());
	if (!sourceAlreadyAdded)
	{
		mSources.push_back(source);
		source->mWorker = mWorker;
	}
}

void RefreshHandler::AddReaderDevice(Device* readerDevice)
{
	assert(
		readerDevice->mOwner->mWorker == nullptr ||
		readerDevice->mOwner->mWorker == mWorker);

	readerDevice->mOwner->mWorker = mWorker;
	mReaderDevices.push_back(readerDevice);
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

	Message* message = new RefreshMessage;
	mWorker->QueueMessage(message);

	LiveDevice::Static_RefreshStarted();
}

bool RefreshHandler::Worker_HandleMessage(std::shared_ptr<Message> message, WorkerData& workerData, float& outRequeueDelay)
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
	bool applyRefresh = false;

	std::lock_guard<std::mutex> lock(mDataMutex);

	if (RefreshLogTick)
		printf("Msg: Refresh Tick() state=%d\n", mData.mState);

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

		LiveDevice::Static_RefreshCompleted(mData.mNewDevices, applyResults);

		mData.mNewDevices.clear();
		mData.mState = State::Idle;
		mSecondsSinceRefresh = 0;

		if (loggingEnabled)
			printf("Msg: Refresh applied\n");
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
