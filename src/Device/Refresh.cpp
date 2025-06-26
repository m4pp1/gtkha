#include "Device/Refresh.h"
#include "Device/Derived/Sources/Source.h"
#include "Device/Derived/Readers/Reader.h"
#include "Loader/Layout/Node/UI/UILayoutNode.h"
#include "Device/DeviceMessageWorkerData.h"
#include "Loader/Layout/Node/Device/DeviceLayoutNode.h" // #include "Device/Live/LiveDevice.h"
#include "Message/MessageWorker.h"
#include "Util/JsonBuf.h"

//
//
//

const float RefreshHandler::DefaultUpdateFrequency = 1.0f;

constexpr bool RefreshLogTick = false;

//
//
//

RefreshHandler* RefreshHandler::gRefreshHandler;

//
//
//

class RefreshThread : public MessageHandler
{
public:
	RefreshThread(const float updateFrequency)
		: MessageHandler()
		, mFrequency(updateFrequency)
		, mSecondsSinceRefresh(1000.0f) // refresh immediately!
	{
		char threadName[64];
		sprintf(threadName, "refresh-%d_secs", (int)updateFrequency);
		printf("starting new refresh thread: %s\n", threadName);
		mWorker = new MessageWorker(new DeviceMessageWorkerData, threadName);
	}

	void StopWorker()
	{
		// wait for and shutdown worker queue
		delete mWorker;
		mWorker = nullptr;		

		// clear up anything left in the queue at shutdown
		for(Device* device : mData.mNewDevices)
			delete device;
		mData.mNewDevices.clear();
	}

	~RefreshThread()
	{
		assert(mAllDevices.size() == 0);
		assert(mReaderDevices.size() == 0);
		assert(mUINodes.size() == 0);
		assert(mRefreshables.size() == 0);
	}

	bool Tick(const bool loggingEnabled)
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

			// note: handle Refreshables before we run DeviceLayoutNode::Static_RefreshCompleted(), as that will delete Devices
			for (Refreshable* refreshable : mRefreshables)
				for(Device* device : mData.mNewDevices)
					if (device->mIniID == refreshable->mDevice->mIniID)
					{
						if (applyResults)
							refreshable->mDevice->RefreshFrom(*device); // roughly per DeviceLayoutNode::Static_RefreshCompleted()
						refreshable->Refreshed();
					}
			DeviceLayoutNode::Static_RefreshCompleted(mAllDevices, mData.mNewDevices, applyResults);
			for (UILayoutNode* node : mUINodes)
				UILayoutNode::Static_PostRefresh(node);

			mData.mNewDevices.clear();
			mData.mState = State::Idle;
			mSecondsSinceRefresh = 0;

			if (loggingEnabled)
				printf("Msg: Refresh applied\n");
		}
		/*else */if (mData.mState == State::Idle) // removed 'else' so it's possible to receive results and queue another refresh in the same tick. useful for 1 second refreshes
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

	// MessageHandler
	virtual bool Worker_HandleMessage(std::shared_ptr<Message> message, MessageWorkerData* workerData, float& outRequeueDelay) override
	{
		const RefreshMessage* refreshMessage = (const RefreshMessage*)message.get();
		
		{
			std::lock_guard<std::mutex> lock(mDataMutex);
			assert(mData.mState == State::WaitingForThread);
			mData.mState = State::BuildingResults;
		}

		std::vector<Device*> newDevices;
		DeviceMessageWorkerData* deviceWorkerData = static_cast<DeviceMessageWorkerData*>(workerData);
		for(Source* source : mSources) // TODO: read is outside a mutex lock
			source->Worker_Populate(*deviceWorkerData, newDevices);
		for (Device* device : mReaderDevices)
		{
			Reader* factory = (Reader*)device->mOwner;
			Device* newDevice = factory->CreateDevice(); // TODO: really this copy should have happened when we created the message
			newDevice->RefreshFrom(*device); // this changes the meaning of RefreshFrom() into a full Clone()
			factory->Worker_UpdateState(newDevice);
			newDevices.push_back(newDevice);
		}
		for (UILayoutNode* node : mUINodes)
			if (node->mLockCount == 0)
				node->Worker_Refresh();

		{
			std::lock_guard<std::mutex> lock(mDataMutex);
			mData.mNewDevices = newDevices;
			mData.mState = State::ResultsWaiting;
			mData.mValid = (mWorker->HasPendingMessages() == false); // fetch state before anything else processed
		}

		return true;
	}
	virtual std::string Worker_Describe() const override { return std::string("Refresh_") + std::to_string(mFrequency); }

protected:
	void _Queue()
	{
		assert(mData.mState == State::Idle);
		mData.mState = State::WaitingForThread;

		Message* message = new RefreshMessage(this);
		mWorker->QueueMessage(message);

		DeviceLayoutNode::Static_RefreshStarted(mAllDevices);
	}

	friend class RefreshHandler; // clumsy, but simpler

	enum class State
	{
		Idle,
		WaitingForThread,
		BuildingResults,
		ResultsWaiting,
	};

	struct Data
	{
		State mState = State::Idle;
		std::vector<Device*> mNewDevices;
		bool mValid;
	} mData;
	std::mutex mDataMutex;

	float mFrequency;
	float mSecondsSinceRefresh;

	std::vector<Source*> mSources;
	std::vector<Device*> mReaderDevices;
	std::vector<UILayoutNode*> mUINodes;
	std::vector<Refreshable*> mRefreshables;
	
	std::vector<Device*> mAllDevices;

	MessageWorker* mWorker;
};

//
//
//

RefreshHandler::RefreshHandler()
{
	assert(gRefreshHandler == nullptr);
	gRefreshHandler = this;
}

void RefreshHandler::StopWorkers()
{
	for(RefreshThread* thread : mThreads)
		thread->StopWorker();
}

RefreshHandler::~RefreshHandler()
{
	for(RefreshThread* thread : mThreads)
		delete thread;
	mThreads.clear();

	assert(gRefreshHandler != nullptr);
	gRefreshHandler = nullptr;
}

RefreshThread* RefreshHandler::FindOrCreateThreadForUpdateFrequency(float updateFrequency)
{
	RefreshThread* targetThread = nullptr;
	for(RefreshThread* iterThread : mThreads)
		if (iterThread->mFrequency == updateFrequency)
			targetThread = iterThread;

	if (!targetThread)
	{
		targetThread = new RefreshThread(updateFrequency);
		mThreads.push_back(targetThread);
	}

	return targetThread;
}

// it's wasteful to add a Source to multiple Threads, but as they are stateless i don't think it's a bug
void RefreshHandler::AddSourceDevice(Device* sourceDevice, Source* source, const float updateFrequency)
{
	RefreshThread* targetThread = FindOrCreateThreadForUpdateFrequency(updateFrequency);

	bool sourceAlreadyAdded = (std::find(targetThread->mSources.begin(), targetThread->mSources.end(), source) != targetThread->mSources.end());
	if (!sourceAlreadyAdded)
	{
		targetThread->mSources.push_back(source);
		source->SetWorker(targetThread->mWorker);
	}

	targetThread->mAllDevices.push_back(sourceDevice);
}

void RefreshHandler::AddReaderDevice(Device* readerDevice, const float updateFrequency)
{
	RefreshThread* targetThread = FindOrCreateThreadForUpdateFrequency(updateFrequency);
	MessageWorker* deviceWorker = readerDevice->mOwner->GetWorker();

	// - It's possible to move the mWorker pointer from the DeviceFactory to the Device,
	//   the restriction mainly exists because Sources populate their Devices,
	//   so Devices on with different Factories mainly makes sense for Readers.
	// - Having a Refresh and Messaging working on different threads would be peculiar is we want to change the behaviour 
	//   for Source, though this likely wouldn't change.
	// - However, per the comment on DeviceFactory::m_Worker, the DeviceFactory is the thing implementing the MessageHandler
	//   so it feels weird for it to be receiving messages from multiple Workers.
	//   It implements Worker_Describe() for MESSAGE_DEBUG, a lesser problem, but would need addressing somehow.
	// - Although it's frustrating that Labels or Images can't refresh at a different rate, the above at least has a logic to it.
	//   If we plan to change it, at least consider the above
	assertm(deviceWorker == nullptr || deviceWorker == targetThread->mWorker,
		"all Devices of a DeviceFactory expected to share a Worker");
	readerDevice->mOwner->SetWorker(targetThread->mWorker);
	targetThread->mReaderDevices.push_back(readerDevice);

	targetThread->mAllDevices.push_back(readerDevice);
}

void RefreshHandler::AddUINode(UILayoutNode* uiNode, const float updateFrequency)
{
	RefreshThread* targetThread = FindOrCreateThreadForUpdateFrequency(updateFrequency);
	uiNode->mWorker = targetThread->mWorker;
	targetThread->mUINodes.push_back(uiNode);
}

void RefreshHandler::AddRefreshable(Refreshable* refreshable, Source* source, const float updateFrequency)
{
	// cloned from AddSourceDevice() above
	RefreshThread* targetThread = FindOrCreateThreadForUpdateFrequency(updateFrequency);

	bool sourceAlreadyAdded = (std::find(targetThread->mSources.begin(), targetThread->mSources.end(), source) != targetThread->mSources.end());
	if (!sourceAlreadyAdded)
	{
		targetThread->mSources.push_back(source);
		source->SetWorker(targetThread->mWorker);
	}

	targetThread->mRefreshables.push_back(refreshable);
}

template<typename T>
bool VectorErase(std::vector<T*>& vec, T* item)
{
	typename std::vector<T*>::iterator iter = std::find(vec.begin(), vec.end(), item);
	if (iter != vec.end())
	{
		vec.erase(iter);
		return true;
	}
	return false;
}

void RefreshHandler::RemoveDevice(Device* device)
{
	for(RefreshThread* iterThread : mThreads)
	{
		VectorErase<Device>(iterThread->mAllDevices, device);
		VectorErase<Device>(iterThread->mReaderDevices, device);
	}
}

void RefreshHandler::RemoveUINode(UILayoutNode* uiNode)
{
	for(RefreshThread* iterThread : mThreads)
		if (VectorErase<UILayoutNode>(iterThread->mUINodes, uiNode))
			return;
}

void RefreshHandler::RemoveRefreshable(Refreshable* refreshable)
{
	for(RefreshThread* iterThread : mThreads)
		if (VectorErase<Refreshable>(iterThread->mRefreshables, refreshable))
			return;
}

MessageWorker* RefreshHandler::GetWorker(const float updateFrequency)
{
	RefreshThread* targetThread = FindOrCreateThreadForUpdateFrequency(updateFrequency);
	return targetThread->mWorker;
}

bool RefreshHandler::Static_Tick(const bool loggingEnabled)
{
	assert(gRefreshHandler);
	return gRefreshHandler->Tick(loggingEnabled);
}

bool RefreshHandler::Tick(const bool loggingEnabled)
{
	for(RefreshThread* thread : mThreads)
		thread->Tick(loggingEnabled);

	return false; // TODO: remove return value, it is unused
}
