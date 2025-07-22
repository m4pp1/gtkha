#include "Modules/SparkFun/SparkFunSources.h"
#include "Loader/Main.h"
#include "Device/Refresh.h"

SparkFunUILayoutNode::SparkFunUILayoutNode()
	: UILayoutNode()
{
}

SparkFunUILayoutNode::~SparkFunUILayoutNode()
{
	RefreshHandler::Static_RemoveRefreshable(this);
	delete mDevice;
}

bool SparkFunUILayoutNode::Load(const HNode* hNode, const LayoutNodeInitData& init)
{
	if (!UILayoutNode::Load(hNode, init))
		return false;

	// we need some kind of Device, so we can be id matched
	std::string sourceName("sparkFunButtons"); // has to match what we set in SparkFunModule::AddSources()
	mDevice = CreateRefreshableDevice(this, sourceName, hNode, init.mRefresh);
	assert(mDevice); // we couldn't find our own factory, or no 'id' was specified
	return (mDevice != nullptr);
}

void SparkFunUILayoutNode::RefreshComplete(Device* sourceDevice, bool applyResults)
{
	assert(sourceDevice); // shouldn't be called from Main_Tick()

	// properties will have already been copied afaics
	ButtonScriptDevice* buttonScriptDevice = (ButtonScriptDevice*)sourceDevice;

	const char* events = buttonScriptDevice->mEvents.Get();
	if (strcmp(events, "none"))
	{
		printf("%s\n", mClickCmd.Get());
	}
}
