#include "nest.h"
#include "curl.h"
#include "ConfigFile.h"

static const char* Server = "smartdevicemanagement.googleapis.com";
static const char* Path = "/v1/enterprises/67297ad4-7913-43ed-aaa2-04a1252abf24/devices";
static const char* ExpectedContentType = "application/json";

void Nest::PopulateState(const ConfigFile& config, Curl& curl, std::vector<State>& nests)
{
	if (const ConfigFile::Section* cfg = config.GetSection("nest"))
	{

	}
	else
		printf("failed to read [nest] from config\n");
}
