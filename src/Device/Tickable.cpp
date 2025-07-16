#include "Device/Tickable.h"
#include "Device/Refresh.h"

void Tickable::RegisterForTick(RefreshHandler& refreshHandler, float updateFrequency)
{
	if (updateFrequency == Const_UseDefaultUpdateFrequency)
		updateFrequency = RefreshHandler::DefaultUpdateFrequency;

	refreshHandler.AddTickable(this, updateFrequency);
}

Tickable::~Tickable()
{
	RefreshHandler::Static_RemoveTickable(this);
}
