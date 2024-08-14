#pragma once
#include "common.h"
#include "Worker.h"

struct Device;
class  Source;

struct RefreshMessage : Message
{
	virtual MessageHandler* GetHandler() override;
	virtual bool ContentsCompatible(const Message& other) const override { return true; }
	virtual size_t GetSize() const override { return sizeof(*this); }
	virtual std::string Describe() const override { return "refresh"; }
};

class RefreshHandler : public MessageHandler
{
public:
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

	std::vector<Source*>* mSources = nullptr;
	std::vector<Device*> mReaderDevices;

	RefreshHandler();

	void Queue();
	void _Queue();

	float mSecondsSinceRefresh = 0;

	virtual bool Worker_HandleMessage(std::shared_ptr<Message> message, WorkerData& workerData, float& outRequeueDelay) override;
	virtual std::string Worker_Describe() const override { return "Refresh"; }

	// called once per second
	bool Tick(const bool loggingEnabled);
};

extern RefreshHandler gRefreshHandler;
