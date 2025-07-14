#include "Loader/Layout/Node/UI/Control/LabelUILayoutNode.h"
#include "Util/ParseText.h"
#include "Util/Exec.h"

bool LabelUILayoutNode::Load(const HNode* hNode, const LayoutNodeInitData& init)
{
	if (!UILayoutNode::Load(hNode, init))
		return false;

	if (strlen(mGetCmd.Get()))
		mIsDynamic = true;

	return true;
}

void LabelUILayoutNode::InternalCreateControls(UIFactory* uiFactory)
{
	mLabel = uiFactory->CreateLabel();
	mLabel->mSizeX.Set(mWidth.Get());

	#ifdef USE_BINDING
	PropertyBinding::Bind(
		this,   &mText, 
		mLabel, &mLabel->mLabel, 
		USE_BINDING_BIDIRECTIONAL);
	#endif		
}

void LabelUILayoutNode::Worker_Refresh()
{
	UILayoutNode::Worker_Refresh();

	if (const char* cmd = mGetCmd.Get(); strlen(cmd))
	{
		Exec::TStringArray lines;
		int ret = Exec::Run(cmd, false, &lines);
		if (ret == 0)
			if (lines.size())
			{
				std::lock_guard<std::recursive_mutex> lock(mDataMutex);

				mText.Set(ParseText(lines[0]).c_str());
			}
	}
}
