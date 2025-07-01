#include "Loader/Layout/Node/UI/Control/SelectUILayoutNode.h"
#include "Util/Exec.h"

SelectUILayoutNode::SelectUILayoutNode()
	: UILayoutNode()
{
	// our caller checks mIsDynamic, so we need to set it here (or ctor)
	mIsDynamic = true;
}

void SelectUILayoutNode::InternalCreateControls(UIFactory* uiFactory)
{
	mSelect = uiFactory->CreateSelect();

	#ifdef SELECT_HAS_LABEL
	mLabel  = uiFactory->CreateLabel();

	#ifdef USE_BINDING
	PropertyBinding::Bind(this, &mText,  mLabel,  &mLabel->mLabel,  false);
	#endif
	#endif
}

void SelectUILayoutNode::CopyPropertiesToUIControls() const
{
	mSelect->mOptions = mOptions;
	mSelect->mSelected = mSelected.Get();
}

bool SelectUILayoutNode::CopyUIControlsToProperties()
{
	int selected = mSelect->mSelected;
	mSelected = selected;

	// - indicate our control doesn't implement GetEventProperty(), 
	//   we'd like to send a message anyway
	//   and we won't be checking the message's mChagnedProperty (as it will be null)
	// - possibly we could instead handle this in UIEvent().
	//   the only current implementation is BasicDeviceUILayoutNode, which *reads* the node
	//   though it would be entirely possible to write it instead,
	//   providing we move the mChangedProperty assert in UILayoutNode::Static_Control_Callback()
	return true;
}

void SelectUILayoutNode::Worker_Refresh()
{
	UILayoutNode::Worker_Refresh();

	const char* cmd = mEnumCmd.Get();

	int selected = -1;
	std::vector<UISelect::Pair> options;
	bool ok = true;

	Exec::TStringArray lines;
	int ret = Exec::Run(cmd, !SelectsNoisy, &lines);
	if (ret == 0)
	{
		for(std::string& line : lines)
		{
			char* buf = const_cast<char*>(line.c_str()); // mmm tasty corruption

			if (strlen(buf))
			{
				char* last = buf + strlen(buf) -1;
				if (*last == '*')
				{
					*last = 0;
					selected = options.size();
				}

				char* delimit = strchr(buf, ',');
				char* text = buf;
				if (delimit)
				{
					*delimit = 0;
					text = delimit + 1;
				}

				UISelect::Pair pair;
				pair.mID = buf;
				pair.mText = text;
				options.push_back(pair);
			}
		}
	}
	else
		ok = false;

	if (options.size() && selected == -1)
		selected = 0; // concession to user error

	if (SelectsNoisy)
		printf("Selects: refresh: %s (selection %d) returned %d\n", cmd, selected, ok);

	// minimal lock to update locals
	{
		std::lock_guard<std::recursive_mutex> lock(mDataMutex);

		mSelected = selected;
		mOptions = options;
	}
}

void SelectUILayoutNode::Worker_Message(const UINodeMessage& message)
{
	int selected, numOptions;
	std::string param;
	bool validSelection;

	// minimal lock to fetch locals
	{
		std::lock_guard<std::recursive_mutex> lock(mDataMutex);

		selected = mSelected.Get();
		numOptions = (int)mOptions.size();

		validSelection = (selected >= 0 && selected < numOptions);
		if (validSelection)
			param = mOptions[selected].mID;
	}

	if (validSelection)
	{
		std::string cmd = mSetCmd.Get();
		cmd += " ";

		cmd += param; // TODO: do we need to quote this?

		if (SelectsNoisy == false)
			cmd += " > /dev/null";

		int ret = system(cmd.c_str());

		if (SelectsNoisy)
			printf("Selects: click: %s returned %d\n", cmd.c_str(), ret);

		// note: we'll leave the control state in the 'new' state and assume it worked
		// rather than Refresh()ing now
	}
	else
		printf("Selects: invalid selection %d (num=%d)", selected, numOptions);
}
