#include "Loader/Layout/Node/Container/RadioGroupLinearContainerLayoutNode.h"
#include "Loader/Layout/Node/UI/Control/Button/RadioButtonUILayoutNode.h"
#include "Device/Refresh.h"
#include "Util/Exec.h"

void RadioGroupLinearContainerLayoutNode::Static_LayoutLoad(const HNode* hNode, LinearContainerLayoutNode* lNode, const LayoutNodeInitData& init)
{
	for(const HNode* hNodeChild : hNode->mChildren)
	{
		if (Static_CreateChild(hNodeChild, lNode, init, true, nullptr))
			;
		else
			LayoutLoad_Fail(hNodeChild);
	}
}

bool RadioGroupLinearContainerLayoutNode::Load(const HNode* hNode, const LayoutNodeInitData& init)
{
	if (!LinearContainerLayoutNode::Load(hNode, init))
		return false;

	init.mRefresh.AddSimpleRefreshable(this, mUpdateFrequency);

	if (const char* getCmd = hNode->GetValue("getCmd"))
		mGetCmd = getCmd;
	else
		assertm(false, "%s: missing getCmd property", hNode->GetID());

	return true;
}

RadioGroupLinearContainerLayoutNode::~RadioGroupLinearContainerLayoutNode()
{
	RefreshHandler::Static_RemoveRefreshable(this);
}

void RadioGroupLinearContainerLayoutNode::Worker_Refresh()
{
	std::lock_guard<std::recursive_mutex> lock(mDataMutex);

	if (mLockCount)
	{
		// one of our child radio buttons has a command queued, disable refreshing
		return;
	}

	Exec::TStringArray lines;
	int ret = Exec::Run(mGetCmd.c_str(), false, &lines);
	if (ret == 0)
	{
		int index = 0;
		for(LayoutNode* child : mChildNodes)
		{
			if (child->Layout_GetType() == RadioButtonUILayoutNode::Layout_NodeType)
			{
				RadioButtonUILayoutNode* radioChild = (RadioButtonUILayoutNode*)child;
				const char* filter = radioChild->mFilter.Get();
				bool pressed = false;

				for(std::string& line : lines)
				{
					const char* cline = line.c_str();
					if (strlen(cline))
					{
						const char* comma = strchr(cline, ',');
						if (comma && !strncmp(cline, filter, comma - cline))
						{
							if (cline[strlen(cline) - 1] == '*')
								pressed = true;
						}
					}
				}

				{
					std::lock_guard<std::recursive_mutex> lock(radioChild->mDataMutex);
					radioChild->mPressed.Set(pressed);
				}
			}

			++index;
		}
	}
}
