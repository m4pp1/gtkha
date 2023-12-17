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

	void Init(const ConfigFile& config, Curl& curl);
	void PopulateState(Curl& curl, std::vector<Thermostat>& thermostats);
	void SetTarget(Curl& curl, const char* deviceID, float target);
}
