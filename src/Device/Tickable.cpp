#include "Device/Tickable.h"
#include "Device/Refresh.h"

void Tickable::RegisterForTick(RefreshHandler& refreshHandler, float updateFrequency)
{
	refreshHandler.AddTickable(this, updateFrequency);
}

Tickable::~Tickable()
{
	RefreshHandler::Static_RemoveTickable(this);
}
