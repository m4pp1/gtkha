#pragma once
#include "common.h"

class RefreshHandler;

// tickable: cheaper version of 'Refreshable'
// - only things which set mIsTickable before RegisterForTick() is called are registered
class Tickable
{
public:
	virtual ~Tickable();

protected:
	friend class RefreshThread;
	friend class ModuleRegistry;

	static constexpr float Const_UseDefaultUpdateFrequency = 0; // means use RefreshHandler::DefaultUpdateFrequency
	void RegisterForTick(RefreshHandler& refreshHandler, float updateFrequency = Const_UseDefaultUpdateFrequency);
	
	void UnregisterForTick();

	// worker thread: describe, for profiler
	virtual std::string Worker_DescribeTickable() const = 0;

	// worker thread: anything slow goes here
	virtual void Worker_Tick() {}

	// main thread: anything quick, or post-tick work (eg. ui update), goes here. dt: time since last tick
	virtual void Main_Tick(float dt) {}

private:
	bool mRegisteredForTick = false;
};
