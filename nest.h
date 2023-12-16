#include <vector>

class ConfigFile;
class Curl;

namespace Nest
{
	struct State
	{
    char mName[256];
		float current;
		float target;
	};

	void PopulateState(const ConfigFile& config, Curl& curl, std::vector<State>& nests);
}
