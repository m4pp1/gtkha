#include "Modules/Keep/KeepModule.h"
#include "Modules/VoiceInput/VoiceInputModule.h"
#include "Layout/Node/UI/UILayoutNode.h"
#include "Util/Config/ConfigFile.h"
#include "Util/ChildProcess.h"
#include <unistd.h>

REGISTER_MODULE_FACTORY(Keep, KeepModule, KeepModule);

constexpr bool DynamicUpdate = true;

// note: if we run the script via 'blah/python3 foo.py', we can't killall it by 'foo.py'
// - which is frustrating as i can't figure out a way to put ~ into the shebang
// - if the killall fails then we asserts inside the ui in some weird way
const char* PythonExecutable = "~/keep/bin/python3";
const char* PythonScript = "./scripts/keep/run.py";
const char* ServerCmd = "server";
const char* ClientCmd = "client";

class KeepUILayoutNode : public UILayoutNode, VoiceInputCallback
{
public:
	KeepUILayoutNode()
		: UILayoutNode()
	{
		if (DynamicUpdate)
			mIsDynamic = true;
		else
			LoadItems();

		mPackingForParent.mFill = true;
	}

	virtual THash GetType() const override { return 'LKEP'; }
	virtual void Reflect(Reflectable::TypeInfo& data) const override {}

	virtual void VoiceCallback(bool success, const char* text) override
	{
		if (success)
		{
			ItemAdd(text);

			ManuallyCopyNonPropertyDataToUIControls();

			// clunk: something other than a ui callback is modifying data
			CopyUIControlToNative();
		}
		else
			printf("keep: failed getting voice input\n", success, text);
	}

protected:
	void InternalCreateControls(UIFactory* uiFactory)
	{
		mListbox = uiFactory->CreateListbox();
		mListbox->mAttemptPreserveScrollPositionOnDirty = true;
		
		mAddButton = uiFactory->CreateButton();
		mAddButton->mLabel = "Add";

		UIBoxContainer::Setup boxSetup;
		boxSetup.AddChild(mListbox,   true,  true, 5);
		boxSetup.AddChild(mAddButton, false, false);
		UIBoxContainer* vbox = uiFactory->CreateBoxContainer(EOrientation::Vertical, &boxSetup);
		vbox->mParentFill = true;
		

		FillListbox();
	}

	// the caller of this refresh hook locks mDataMutex
	// it is also locked in by UIEvent's caller
	// so this can be considered threadsafe
	virtual void Worker_InternalRefresh() override
	{
		if (DynamicUpdate)
		{
			// on our first refresh, we'll attempt a few retries as on slower machines
			// the server hasn't finished starting up yet.
			// note that this will stall the refresh thread, so we should be running
			// on a low-refresh frequency
			const int numTry = (mFirstRefresh == true) ? 5 : 1;
			mFirstRefresh = false;

			for(int i=0; i < numTry; ++i)
			{
				if (LoadItems())
					break;

				printf("keep: no items from server, sleeping before retry\n");
				sleep(2);
			}
		}

		// note that ManuallyCopyNonPropertyDataToUIControls() is called from RefreshComplete()
	}

	void UIEvent(UIControl* control, UINodeMessage& outMessage)
	{
		if (control == mAddButton)
		{
			if (VoiceInputModule* module = ModuleRegistry::Static_Find<VoiceInputModule>())
			{
				// TODO: probably we should have a mechanism of cancelling this, called from our dtor
				// possibly we should also pass in a window title
				module->Request(this);
			}
		}
		else if (control == mListbox)
		{
			const int rowIndex = mListbox->mSelected;
			printf("keep: row clicked %d\n", rowIndex);

			// toggle checked
			if (rowIndex < mListbox->mRows.size())
			{
				int itemIndex = mListbox->mRows[rowIndex].mID;

				ItemToggleCheck(itemIndex);

				FillListbox();
			}
		}

		// don't call Worker_HandleMessage()
		outMessage.mChangedControl = nullptr;
	}

	virtual void ManuallyCopyNonPropertyDataToUIControls() override
	{
		FillListbox();
	}

private:
	std::string BuildClientCmd()
	{
		return std::string(PythonExecutable) + " " + PythonScript + " " + ClientCmd + " ";
	}

	// this is slow, but it's running on a low-frequency background thread
	// so hopefully this is ok
	bool LoadItems()
	{
		mItems.clear();

		// you must set this up first, see header comment in python script
		std::string cmd = BuildClientCmd();
		cmd.append("list");
		if (FILE* pipe = popen(cmd.c_str(), "r"))
		{
			char buf[256];
			while(fgets(buf, sizeof(buf), pipe))
			{
				if (strlen(buf))
					buf[strlen(buf)-1] = 0;

				char* tab = strchr(buf, '\t');
				if (tab)
				{
					*tab = 0;

					Item item;
					item.mName = buf;
					item.mChecked = atoi(tab + 1);
					mItems.push_back(item);
				}
			}

			pclose(pipe);
		} else perror("Keep: popen() failed - ");

		return (mItems.size() != 0);
	}

	void FillListbox()
	{
		mListbox->mDirty = true;
		mListbox->mRows.clear();

		for(int pass = 0; pass < 2; ++pass)
		{
			int itemIndex = 0;
			for(const Item& item : mItems)
			{
				if ((int)item.mChecked == pass)
				{
					UIListbox::Row listRow;

					listRow.mText = item.mName;
					listRow.mID = itemIndex; // store row's index in mItems[]
					listRow.mFlags |= UIListbox::Row::Flag_Large;
					if (item.mChecked)
						listRow.mFlags |= UIListbox::Row::Flag_Italic;

					mListbox->mRows.push_back(listRow);
				}

				itemIndex++;
			}
		}
	}

	void ItemToggleCheck(int itemIndex)
	{
		Item& item = mItems[itemIndex];
		item.mChecked = !item.mChecked;

		// note: mDataMutex prevents us from running at the same time as the refresh
		std::string cmd = BuildClientCmd();
		cmd.append("set \"");
		cmd.append(item.mName);
		cmd.append("\" ");
		cmd.append(item.mChecked ? "1" : "0");

		system(cmd.c_str());
	}

	void ItemAdd(const char* text)
	{
		Item item;
		item.mName = text;
		item.mChecked = false;
		mItems.insert(mItems.begin(), item);

		std::string cmd = BuildClientCmd();
		cmd.append("add \"");
		cmd.append(item.mName);
		cmd.append("\"");

		system(cmd.c_str());
	}

private:
	struct Item
	{
		static bool comparitor(const Item& a, const Item& b)
		{
			int dirDiff = !a.mChecked - !b.mChecked; // negation ensures directories come first
			return dirDiff;
		}

		std::string mName;
		bool mChecked;
	};
	std::vector<Item> mItems;
	bool mFirstRefresh = true;

	UIListbox* mListbox;
	UIButton* mAddButton;
};

KeepModule::KeepModule(const InitParams& initParams)
	: Module(initParams)
	, mServer(nullptr)
{
}

void KeepModule::InitMainWindow(const InitMainWindowState& initMainWindowState)
{
	std::vector<const char*> childArgs;
	childArgs.push_back(PythonExecutable);
	childArgs.push_back(PythonScript);
	childArgs.push_back(ServerCmd);
	childArgs.push_back(nullptr);

	assert(!mServer);
	mServer = new ChildProcess("keep", childArgs.data(), PythonScript);
}

KeepModule::~KeepModule()
{
	delete mServer;
}

bool KeepModule::CreateUINode(const HNode* hNode, LayoutNode* parentLayoutNode, const LayoutNodeInitData& init, const bool bTest, UILayoutNode** outNode)
{
	if (hNode->mName == "keep")
	{
		if (!bTest) *outNode = parentLayoutNode->CreateChild<KeepUILayoutNode>(hNode, init);
		return true;
	}

	return false;
}
