#pragma once
#include "common.h"
#include "Refresh/Refreshable.h"
#include "Refresh/Tickable.h"
#include "Message/Message.h"

struct Device;
class  Source;
class  MessageWorker;
struct UILayoutNode;
class  RefreshThread;

struct RefreshMessage : Message
{
	RefreshMessage(MessageHandler* handler) : Message(handler) {}
	RefreshMessage() = delete;

	virtual bool ContentsCompatible(const Message& other) const override { return true; }
	virtual size_t GetSize() const override { return sizeof(*this); }
	virtual std::string Describe() const override { return "refresh"; }
};

class RefreshHandler
{
public:
	static const float DefaultUpdateFrequency;
	static bool Debug_PerFrameLogging;
	static bool Debug_OnlyStateChangeLogging;
	static bool Debug_OnlyQueueLogging;

	RefreshHandler();

	static void Static_StopWorkers() { gRefreshHandler->StopWorkers(); }
	void StopWorkers();
	~RefreshHandler();

	// fixme: callers would ideally already have this
	static RefreshHandler& Static_Get() { assert(gRefreshHandler); return *gRefreshHandler; }

	// Device registration
	void AddSimpleRefreshable(Refreshable* refreshable, const float updateFrequency);
	void AddDeviceRefreshable(Refreshable* refreshable, const float updateFrequency, Source* source, Device* device);
	void AddTickable(Tickable* tickable, const float updateFrequency);

	// Unregistration
	static void Static_RemoveRefreshable(Refreshable* item) { gRefreshHandler->RemoveDeviceRefreshable(item); }
	static void Static_RemoveTickable(Tickable* tickable) { gRefreshHandler->RemoveTickable(tickable); }
	void RemoveDeviceRefreshable(Refreshable* refreshable);
	void RemoveTickable(Tickable* tickable);

	MessageWorker* GetWorker(const float updateFrequency);

	// called once per second
	static bool Static_Tick(float deltaSecs);

private:
	bool Tick(float deltaSecs);
	RefreshThread* FindOrCreateThreadForUpdateFrequency(float updateFrequency);

	static RefreshHandler* gRefreshHandler;
	std::vector<RefreshThread*> mThreads;
};
