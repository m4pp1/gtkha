#include <vector>
#include <string>

class ConfigFile;
class Curl;

namespace Nest
{
	struct Thermostat
	{
		char mID[1024];
    char mName[1024];
		float mCurrent;
		float mTarget;
	};

	void PopulateState(const ConfigFile& config, Curl& curl, std::vector<Thermostat>& thermostats);
	std::string Get(Curl& curl, const char* bearerToken, std::vector<Thermostat>& thermostats);
}
