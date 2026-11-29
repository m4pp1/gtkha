#include "Modules/Keep/KeepModule.h"
#include "Modules/VoiceInput/VoiceInputModule.h"
#include "Layout/Node/UI/UILayoutNode.h"
#include "Util/Config/ConfigFile.h"

REGISTER_MODULE_FACTORY(Keep, KeepModule, KeepModule);

constexpr bool DynamicUpdate = true;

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
		
		mPackingForParent.mFill = true;

		FillListbox();
	}

	// the caller of this refresh hook locks mDataMutex
	// it is also locked in by UIEvent's caller
	// so this can be considered threadsafe
	virtual void Worker_InternalRefresh() override
	{
		if (DynamicUpdate)
			LoadItems();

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
	const char* RunCmd = "~/keep/bin/python3 ./scripts/keep/run.py";

	// this is slow, but it's running on a low-frequency background thread
	// so hopefully this is ok
	void LoadItems()
	{
		mItems.clear();

		// you must set this up first, see header comment in python script
		std::string cmd = RunCmd;
		cmd.append(" list");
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
		}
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
				if ((int)item.mChecked != pass)
					continue;

				UIListbox::Row listRow;

				listRow.mText = item.mName;
				listRow.mID = itemIndex++;
				listRow.mFlags |= UIListbox::Row::Flag_Large;
				if (item.mChecked)
					listRow.mFlags |= UIListbox::Row::Flag_Italic;

				mListbox->mRows.push_back(listRow);
			}
		}
	}

	void ItemToggleCheck(int itemIndex)
	{
		Item& item = mItems[itemIndex];
		item.mChecked = !item.mChecked;

		// note: mDataMutex prevents us from running at the same time as the refresh
		std::string cmd = RunCmd;
		cmd.append(" set \"");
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

		std::string cmd = RunCmd;
		cmd.append(" add \"");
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

	UIListbox* mListbox;
	UIButton* mAddButton;
};

KeepModule::KeepModule(const InitParams& initParams)
	: Module(initParams)
{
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
