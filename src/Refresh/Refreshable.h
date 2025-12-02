#pragma once
#include "common.h"

struct Device;

// note that deriving from Refreshable doesn't mean you will get callbacks.
// you only get callbacks once you call a Register function in RefreshHandler.
class Refreshable
{
public:
	// worker thread: describe, for profiler
	virtual std::string Worker_DescribeRefreshable() const = 0;

	// main thread: being queued for refresh on worker thread
	virtual void RefreshStarted() { assert(false); }

	// worker thread: any work to do
	virtual void Worker_Refresh() {}

	// main thread: refresh process has completed, results if applicable/available
	virtual void RefreshComplete(Device* sourceDevice, bool applyResults) { assert(false); }
};
