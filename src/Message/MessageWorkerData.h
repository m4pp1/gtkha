#pragma once
#include "common.h"

struct JsonBuf;
class  Curl;

struct MessageWorkerData
{
	MessageWorkerData(JsonBuf& jsonBuf, Curl& curl)
		: mJsonBuf(jsonBuf)
		, mCurl(curl)
	{
	}

	JsonBuf& mJsonBuf;
	Curl& mCurl;
};
