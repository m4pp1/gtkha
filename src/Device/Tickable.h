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

	void RegisterForTick(RefreshHandler& refreshHandler, float updateFrequency);
	
	// worker thread: anything slow goes here
	virtual void Worker_Tick() {}

	// main thread: anything quick, or post-tick work (eg. ui update), goes here
	virtual void Main_Tick() {}
};
