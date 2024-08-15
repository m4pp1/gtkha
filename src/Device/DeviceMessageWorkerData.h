#pragma once
#include "common.h"
#include "Message/MessageWorkerData.h"
#include "Util/JsonBuf.h"
#include "Util/Curl.h"

// previously this was passed and stored references to each member
// but so few things use it that it's simplier to just add the includes and store directly as members
struct DeviceMessageWorkerData : MessageWorkerData
{
	JsonBuf mJsonBuf;
	Curl mCurl;
};
