#include "Refresh/Tickable.h"
#include "Refresh/Refresh.h"

void Tickable::RegisterForTick(RefreshHandler& refreshHandler, float updateFrequency)
{
	if (updateFrequency == Const_UseDefaultUpdateFrequency)
		updateFrequency = RefreshHandler::DefaultUpdateFrequency;

	refreshHandler.AddTickable(this, updateFrequency);

	mRegisteredForTick = true;
}

Tickable::~Tickable()
{
	UnregisterForTick();
}

void Tickable::UnregisterForTick()
{
	if (mRegisteredForTick)
	{
		mRegisteredForTick = false;
		RefreshHandler::Static_RemoveTickable(this);
	}
}
