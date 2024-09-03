#pragma once
#include "Contrib/tiny-json.h"

struct JsonBuf
{
	static const size_t MaxNodes = 512;
	json_t mNodes[MaxNodes];	

	// note: modifies buffer
	const json_t* create(char* buffer)
	{
		return json_create(buffer, mNodes, MaxNodes);
	}
	const json_t* create(std::string& string)
	{
		return create(const_cast<char*>(string.c_str()));
	}
};
