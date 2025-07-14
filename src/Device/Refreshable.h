#pragma once
#include "common.h"

struct Device;

// note that deriving from Refreshable doesn't mean you will get callbacks.
// you only get callbacks once you call a Register function in RefreshHandler.
class Refreshable
{
public:
	virtual void RefreshStarted() = 0;
	virtual void RefreshComplete(Device* sourceDevice, bool applyResults) = 0;
};
