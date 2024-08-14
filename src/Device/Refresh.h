#pragma once
#include "common.h"
#include "Worker.h"

struct Device;
class  Source;

struct RefreshMessage : Message
{
	RefreshMessage(MessageHandler* handler) : mHandler(handler) { assert(handler); }

	virtual MessageHandler* GetHandler() override { return mHandler; }
	virtual bool ContentsCompatible(const Message& other) const override { return true; }
	virtual size_t GetSize() const override { return sizeof(*this); }
	virtual std::string Describe() const override { return "refresh"; }

	MessageHandler* mHandler = nullptr;
};

class RefreshHandler
{
public:
	static const float DefaultUpdateFrequency;

	RefreshHandler();
	~RefreshHandler();

	void AddSourceDevice(Device* sourceDevice, Source* source, const float updateFrequency);
	void AddReaderDevice(Device* readerDevice, const float updateFrequency);

	/*void Queue();
	void _Queue();*/

	// called once per second
	static bool Static_Tick(const bool loggingEnabled);

private:
	bool Tick(const bool loggingEnabled);

	enum class State
	{
		Idle,
		WaitingForThread,
		BuildingResults,
		ResultsWaiting,
	};

	struct Data // TODO: probably merge this with Thread
	{
		State mState = State::Idle;
		std::vector<Device*> mNewDevices;
		bool mValid;
	};

	class Thread : public MessageHandler
	{
	public:
		Thread(const float updateFrequency);
		~Thread();

		bool Tick(const bool loggingEnabled);
		void _Queue(); // TODO: probably doesn't need to be public

		// MessageHandler
		virtual bool Worker_HandleMessage(std::shared_ptr<Message> message, WorkerData& workerData, float& outRequeueDelay) override;
		virtual std::string Worker_Describe() const override { return "Refresh"; }

	protected:
		friend class RefreshHandler;

		float mFrequency;
		float mSecondsSinceRefresh;

		std::vector<Source*> mSources;
		std::vector<Device*> mReaderDevices;
		
		std::vector<Device*> mAllDevices;

		Worker* mWorker;
		Data mData;
		std::mutex mDataMutex;
	};
	std::vector<Thread*> mThreads;
	Thread* FindThreadForUpdateFrequency(float updateFrequency);
};
