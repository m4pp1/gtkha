#include "Refresh/Refresh.h"
#include "Device/Source/Source.h"
#include "Device/Base/Device.h"
#include "Device/Message/DeviceMessageWorkerData.h"
#include "Message/MessageWorker.h"
#include "Util/JsonBuf.h"
#include "Util/Profile.h"

//
//
//

const float RefreshHandler::DefaultUpdateFrequency = 1.0f;
bool RefreshHandler::Debug_PerFrameLogging = false; // managed externally
bool RefreshHandler::Debug_OnlyStateChangeLogging = false; // managed externally
bool RefreshHandler::Debug_OnlyQueueLogging = false; // managed externally

//
//
//

RefreshHandler* RefreshHandler::gRefreshHandler;

//
//
//

struct RefreshMessage : Message
{
	RefreshMessage(MessageHandler* handler) : Message(handler) {}
	RefreshMessage() = delete;

	virtual bool ContentsCompatible(const Message& other) const override { return true; }
	virtual size_t GetSize() const override { return sizeof(*this); }
	virtual std::string Describe() const override { return "refresh"; }
};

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
		, mGlobalTimer(0)
		, mGlobalLastMainTickTime(0)
	{
		sprintf(mThreadName, "refresh-%.02f_secs", updateFrequency);
		printf("starting new refresh thread: %s\n", mThreadName);
		mWorker = new MessageWorker(new DeviceMessageWorkerData, mThreadName);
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
		assert(mRefreshables.size() == 0);
		assert(mTickables.size() == 0);
	}

	bool Tick(float deltaSecs)
	{
		uint profileFlags = ((RefreshHandler::Debug_PerFrameLogging) ? 0 : ProfileBlock::Flag_Mute) | ProfileBlock::Flag_NoLineBreak;
		ProfileBlock profile(mThreadName, profileFlags);

		bool applyRefresh = false;

		std::lock_guard<std::mutex> lock(mDataMutex);

		//if (mFrequency == 0.1f) printf("state = %d\n", mData.mState);

		mSecondsSinceRefresh += deltaSecs;

		if (mData.mState == State::ResultsWaiting)
		{
			// interacting with a widget while a refresh is active means that when the refresh completes
			// it will apply a ui update changing the widget state back to data which is potentially stale.
			// we could
			// - apply filtering, skip the apply for any devices in the queue
			// - reapply the ui update when the message completes anyway (fiddly)
			// for now, we'll go for the simple option and ignore the apply, another will be along soon enough
			bool applyResults = mData.mValid;

			if (RefreshHandler::Debug_OnlyStateChangeLogging)
				printf("Msg: Refresh %s\n", applyResults ? "applying" : "skip apply - messages pending");

			for (const RegisteredRefreshable& reg : mRefreshables)
			{
				Device* sourceDevice = nullptr;
				bool pass = false;

				if (reg.mOptionalFilter == nullptr)
					pass = true;
				else
				{
					for(Device* testDevice : mData.mNewDevices)
						if (reg.mOptionalFilter->IDMatches(testDevice))
						{
							sourceDevice = testDevice;
							pass = true;
						}

					if (!sourceDevice)
						printf("refreshable id \'%s\' was registered with a filter device \'%s\' (Source \'%s\'), but no matching device appeared in refresh data\n", 
							reg.mRefreshable->Worker_DescribeRefreshable().c_str(), // calling Worker_DescribeRefreshable() from the main thread is strictly wrong
							reg.mOptionalFilter->mIniID.c_str(),
							reg.mSource->GetName());
				}

				if (sourceDevice)
					sourceDevice->PreRefresh();
					
				reg.mRefreshable->RefreshComplete(sourceDevice, applyResults && pass);
			}

			for(Device* device : mData.mNewDevices)
				delete device;
			mData.mNewDevices.clear();

			mData.mState = State::Idle;
			#if 0 // there are good reasons why we might want this, but i'm going with the more correct option of removing it
			mSecondsSinceRefresh = 0;
			#endif

			if (RefreshHandler::Debug_OnlyStateChangeLogging)
				printf("Msg: Refresh applied\n");
		}
		/*else */if (mData.mState == State::Idle) // removed 'else' so it's possible to receive results and queue another refresh in the same tick. useful for 1 second refreshes
		{
			if (mSecondsSinceRefresh >= mFrequency)
			{
				if (RefreshHandler::Debug_OnlyQueueLogging)
					printf("Msg: Queue %.02fs refresh\n", mFrequency);

				mSecondsSinceRefresh = 0;
				_Queue();

				applyRefresh = true;
			}
		}

		const bool log = false;//(mFrequency == 1.0f);
		mGlobalTimer += deltaSecs;
		float timeSinceLastMainTick = (mGlobalTimer - mGlobalLastMainTickTime);
		if (log) printf("%.02fsec: mGlobalTimer=%.02f dt=%.02f since=%.02f\n", mFrequency, mGlobalTimer, deltaSecs, timeSinceLastMainTick);
		if (timeSinceLastMainTick >= mFrequency)
		{
			if (log) printf("%.02fsec: timer fired with dt %.02f\n", mFrequency, timeSinceLastMainTick);

			for(Tickable* tickable : mTickables)
				tickable->Main_Tick(timeSinceLastMainTick);

			mGlobalLastMainTickTime = mGlobalTimer;
		}

		return applyRefresh;
	}

	// MessageHandler
	virtual bool Worker_HandleMessage(std::shared_ptr<Message> message, MessageWorkerData* workerData, float& outRequeueDelay) override
	{
		const RefreshMessage* refreshMessage = (const RefreshMessage*)message.get();
		
		const bool profileEnabled = false;//(mFrequency == 0.1f);//true;
		const int profileFlags = profileEnabled ? 0 : ProfileBlock::Flag_Mute;
		ProfileBlock profile(mThreadName, profileFlags);
		const int childProfileFlags = profileFlags | ProfileBlock::Flag_NoLineBreak;

		{
			//ProfileBlock inner("lock1", childProfileFlags, &profile);
			std::lock_guard<std::mutex> lock(mDataMutex);
			assert(mData.mState == State::WaitingForThread);
			mData.mState = State::BuildingResults;
		}

		std::vector<Device*> newDevices;
		DeviceMessageWorkerData* deviceWorkerData = static_cast<DeviceMessageWorkerData*>(workerData);
		for(Source* source : mSources) // TODO: read is outside a mutex lock
		{
			ProfileBlock inner(std::string("src:") + source->GetName(), childProfileFlags, &profile);
			source->Worker_Populate(*deviceWorkerData, newDevices);
		}
		for(RegisteredRefreshable& reg : mRefreshables)
		{
			ProfileBlock inner(std::string("ref:") + reg.mRefreshable->Worker_DescribeRefreshable(), childProfileFlags, &profile);
			reg.mRefreshable->Worker_Refresh();
		}
		for(Tickable* tickable : mTickables)
		{
			ProfileBlock inner(std::string("tic:") + tickable->Worker_DescribeTickable(), childProfileFlags, &profile);
			tickable->Worker_Tick();
		}

		{
			//ProfileBlock inner("lock2", childProfileFlags, &profile);
			std::lock_guard<std::mutex> lock(mDataMutex);
			mData.mNewDevices = newDevices;
			mData.mState = State::ResultsWaiting;
			mData.mValid = (mWorker->HasPendingMessages() == false); // fetch state before anything else processed
		}

		return true;
	}
	virtual std::string Worker_Describe() const override { return std::string("Refresh_") + std::to_string(mFrequency); }

	struct RegisteredRefreshable
	{
		Refreshable* mRefreshable;
		Source* mSource;
		Device* mOptionalFilter = nullptr;
	};

	void AddRefreshable(const RegisteredRefreshable& newReg)
	{
		for(const RegisteredRefreshable& oldReg : mRefreshables)
		{
			bool alreadyExists = 
				newReg.mRefreshable == oldReg.mRefreshable &&
				newReg.mOptionalFilter == oldReg.mOptionalFilter;

			assertm(!alreadyExists, "refreshable already registered"); // be aware both Device and mIsDynamic can register
		}

		mRefreshables.push_back(newReg);
	}

protected:
	void _Queue()
	{
		assert(mData.mState == State::Idle);
		mData.mState = State::WaitingForThread;

		Message* message = new RefreshMessage(this);
		mWorker->QueueMessage(message);

		for (const RegisteredRefreshable& reg : mRefreshables)
			reg.mRefreshable->RefreshStarted();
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

	const float mFrequency;
	float mSecondsSinceRefresh;

	float mGlobalTimer;
	float mGlobalLastMainTickTime;

	std::vector<Source*> mSources;
	std::vector<RegisteredRefreshable> mRefreshables;
	std::vector<Tickable*> mTickables;
	
	char mThreadName[64];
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
	assert(updateFrequency > 0.0f);

	RefreshThread* targetThread = nullptr;
	for(RefreshThread* iterThread : mThreads)
		if (iterThread->mFrequency == updateFrequency)
			targetThread = iterThread;

	if (!targetThread)
	{
		targetThread = new RefreshThread(updateFrequency);
		mThreads.push_back(targetThread);

		// cleans up the debug output by keeping these in frequency order
		std::sort(mThreads.begin(), mThreads.end(), 
			[](const RefreshThread* lhs, RefreshThread* rhs)
			{
				return lhs->mFrequency < rhs->mFrequency;
			});
	}

	return targetThread;
}

void RefreshHandler::AddSimpleRefreshable(Refreshable* refreshable, const float updateFrequency)
{
	RefreshThread* targetThread = FindOrCreateThreadForUpdateFrequency(updateFrequency);

	RefreshThread::RegisteredRefreshable reg;
	reg.mRefreshable = refreshable;
	targetThread->AddRefreshable(reg);
}

// it's wasteful to add a Source to multiple Threads, but as they are stateless i don't think it's a bug
void RefreshHandler::AddDeviceRefreshable(Refreshable* refreshable, const float updateFrequency, Source* source, Device* device)
{
	// cloned from AddSourceDevice() above
	RefreshThread* targetThread = FindOrCreateThreadForUpdateFrequency(updateFrequency);
	MessageWorker* deviceWorker = device->mOwner->GetWorker();

	bool sourceAlreadyAdded = (std::find(targetThread->mSources.begin(), targetThread->mSources.end(), source) != targetThread->mSources.end());
	if (!sourceAlreadyAdded)
	{
		targetThread->mSources.push_back(source);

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
		source->SetWorker(targetThread->mWorker);
	}

	RefreshThread::RegisteredRefreshable reg;
	reg.mRefreshable = refreshable;
	reg.mSource = source;
	reg.mOptionalFilter = device;
	targetThread->AddRefreshable(reg);
}

void RefreshHandler::RemoveDeviceRefreshable(Refreshable* refreshable)
{
	for(RefreshThread* iterThread : mThreads)
	{
		for(std::vector<RefreshThread::RegisteredRefreshable>::iterator regIter = iterThread->mRefreshables.begin(); regIter != iterThread->mRefreshables.end();)
			if (regIter->mRefreshable == refreshable)
				regIter = iterThread->mRefreshables.erase(regIter);
			else
				++regIter;
	}
}

void RefreshHandler::AddTickable(Tickable* tickable, const float updateFrequency)
{
	RefreshThread* targetThread = FindOrCreateThreadForUpdateFrequency(updateFrequency);
	targetThread->mTickables.push_back(tickable);
}

void RefreshHandler::RemoveTickable(Tickable* tickable)
{
	for(RefreshThread* iterThread : mThreads)
	{
		std::vector<Tickable*>::iterator iter = std::find(iterThread->mTickables.begin(), iterThread->mTickables.end(), tickable);
		if (iter != iterThread->mTickables.end())
		{
			iterThread->mTickables.erase(iter);
			return;
		}
	}
}

MessageWorker* RefreshHandler::GetWorker(const float updateFrequency)
{
	RefreshThread* targetThread = FindOrCreateThreadForUpdateFrequency(updateFrequency);
	return targetThread->mWorker;
}

bool RefreshHandler::Static_Tick(float deltaSecs)
{
	assert(gRefreshHandler);
	return gRefreshHandler->Tick(deltaSecs);
}

bool RefreshHandler::Tick(float deltaSecs)
{
	for(RefreshThread* thread : mThreads)
		thread->Tick(deltaSecs);

	return false; // TODO: remove return value, it is unused
}
