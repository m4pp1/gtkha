#include "Loader/Layout/Node/UI/Control/SliderUILayoutNode.h"
#include "Util/Exec.h"

SliderUILayoutNode::SliderUILayoutNode()
	: UILayoutNode()
{
	// our caller checks mIsDynamic, so we need to set it here (or ctor)
	mIsDynamic = true;
}

void SliderUILayoutNode::InternalCreateControls(UIFactory* uiFactory)
{
	mLabel  = uiFactory->CreateLabel();
	mSlider = uiFactory->CreateSlider();
	mSlider->mParentFill = true;

	mLabel->mSizeX = ButtonWidth; // when we have a grid with BasicDeviceUI (button+slider) we'd like this node to look consistent
	
	#ifdef USE_BINDING
	PropertyBinding::Bind(this, &mText,  mLabel,  &mLabel->mLabel,  false);
	PropertyBinding::Bind(this, &mValue, mSlider, &mSlider->mValue, USE_BINDING_BIDIRECTIONAL);
	#endif
}

void SliderUILayoutNode::Worker_Refresh()
{
	UILayoutNode::Worker_Refresh();

	const char* cmd = mGetCmd.Get();
	Exec::TStringArray results;
	int errorlevel = Exec::Run(cmd, false, &results);
	if (errorlevel == 0)
	{
		for(const std::string& stlLine : results)
		{
			const char* line = stlLine.c_str();

			float value = 0;
			if (sscanf(line, "%f", &value) == 1)
			{
				if (SlidersNoisy)
					printf("Sliders: refresh: %s returned %.02f\n", cmd, value);

				std::lock_guard<std::recursive_mutex> lock(mDataMutex);
				mValue.Set(value);
			}

			return;
		}
	}
}

bool SliderUILayoutNode::Worker_Message(const UINodeMessage& message)
{
	float value;
	{
		std::lock_guard<std::recursive_mutex> lock(mDataMutex);
		value = mValue.Get();
	}

	char cmd[512];
	sprintf(cmd, "%s %.02f", mSetCmd.Get(), value);

	int ret = Exec::Run(cmd, !SlidersNoisy, nullptr);

	if (SlidersNoisy)
		printf("Sliders: click: %s returned %d\n", cmd, ret);

	return true;
}
