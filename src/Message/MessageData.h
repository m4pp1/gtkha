#pragma once
#include "common.h"

struct JsonBuf;
class  Curl;

struct WorkerData
{
	WorkerData(JsonBuf& jsonBuf, Curl& curl)
		: mJsonBuf(jsonBuf)
		, mCurl(curl)
	{
	}

	JsonBuf& mJsonBuf;
	Curl& mCurl;
};
