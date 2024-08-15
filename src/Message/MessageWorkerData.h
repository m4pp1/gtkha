#pragma once
#include "common.h"

// just a struct with a virtual destructor so we can 'delete' it from MessageWorker dtor
struct MessageWorkerData
{
	virtual ~MessageWorkerData() {}
};
