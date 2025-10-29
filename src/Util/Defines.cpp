#include "Util/Defines.h"

Defines* Defines::gThis;

Defines& Defines::GetSingleton()
{
	if (gThis == nullptr)
		gThis = new Defines();

	return *gThis;
}

void Defines::Register(const std::string& name, const bool enable)
{
	if (enable)
		GetSingleton().mRegistered.push_back(name);
}

bool Defines::IfDef(const std::string& name)
{
	return std::find(
		GetSingleton().mRegistered.begin(), 
		GetSingleton().mRegistered.end(), 
		name) != GetSingleton().mRegistered.end();
}
