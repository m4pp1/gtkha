#include "Modules/SparkFun/SparkFunSources.h"
#include "Modules/SparkFun/SparkFunModule.h"
#include "Loader/Main.h"
#include "Device/Refresh.h"

void ButtonScriptSource::Worker_Populate(DeviceMessageWorkerData& workerData, std::vector<Device*>& devices)
{
	std::lock_guard<std::mutex> lock(SparkFunModule::Static_GetClientMutex());

	ScriptSource::Worker_Populate(workerData, devices);
}

//
//
//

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

	SparkFunLayoutNodeInitData& sparkFunInit = (SparkFunLayoutNodeInitData&)init;

	// force anything which is going to do SparkFun things onto the SparkFun thread
	mDevice = CreateRefreshableDevice(this, sparkFunInit.mSourceName, hNode, init.mRefresh, SparkFunModule::SparkFun_UpdateFrequency);
	assert(mDevice); // we couldn't find our own factory, or no 'id' was specified
	return (mDevice != nullptr);
}

void SparkFunUILayoutNode::RefreshComplete(Device* sourceDevice, bool applyResults)
{
	if (!sourceDevice)
	{
		printf("SparkFunUILayoutNode::RefreshComplete() shouldn't be called from Main_Tick()\n");
		return;
	}

	// properties will have already been copied afaics
	ButtonScriptDevice* buttonScriptDevice = (ButtonScriptDevice*)sourceDevice;

	const char* events = buttonScriptDevice->mEvents.Get();
	if (strlen(events))
	{
		// is an event source, eg. buttons,twists
		if (!strcmp(events, "none"))
		{
		}
		else // should really be checking for "clicked", other things can also happen
		{
			printf("%s/%s: got %s\n", mName.c_str(), sourceDevice->mName.Get(), events);

			// copy the buffer so we can corrupt it with strtok()
			FixedStringPropertyData eventsCopy(buttonScriptDevice->mEvents);
			char* nonConstEvents = const_cast<char*>(eventsCopy.Get());

			const char delimit[] = "|";
			char* state;
			for(char* token = strtok_r(nonConstEvents, delimit, &state); token; token = strtok_r(nullptr, delimit, &state))
			{
				if (!strcmp(token, "clicked"))
				{
					bool clickNoisy = true;

					const char* cmd = mClickCmd.Get();
					int ret = Exec::Run(cmd, !clickNoisy);
					if (clickNoisy)
						printf("SparkFunUILayoutNode: clicked: %s returned %d\n", cmd, ret);
				}
			}
		}
	}
	#if 0
	else
	{
		// is some other kind of source
		printf("flag:%d value:%.02f text:%s\n", buttonScriptDevice->mFlag.Get(), buttonScriptDevice->mValue.Get(), buttonScriptDevice->mText.Get());
	}
	#endif
}
