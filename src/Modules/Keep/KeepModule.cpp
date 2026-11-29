#include "Modules/Keep/KeepModule.h"
#include "Layout/Node/UI/UILayoutNode.h"
#include "Util/Config/ConfigFile.h"

REGISTER_MODULE_FACTORY(Keep, KeepModule, KeepModule);

class KeepUILayoutNode : public UILayoutNode
{
public:
	KeepUILayoutNode()
		: UILayoutNode()
	{
		LoadItems();
	}

	virtual THash GetType() const override { return 'LKEP'; }
	virtual void Reflect(Reflectable::TypeInfo& data) const override {}

protected:
	void InternalCreateControls(UIFactory* uiFactory)
	{
		mListbox = uiFactory->CreateListbox();
		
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

	void UIEvent(UIControl* control, UINodeMessage& outMessage)
	{
		if (control == mAddButton)
		{
			printf("keep: row add clicked\n");
		}
		else if (control == mListbox)
		{
			const int rowIndex = mListbox->mSelected;
			printf("keep: row clicked %d\n", rowIndex);
		}

		// don't call Worker_HandleMessage()
		outMessage.mChangedControl = nullptr;
	}

private:
	void LoadItems()
	{
		mItems.clear();

		// you must set this up first, see header comment in python script
		std::string cmd = "~/keep/bin/python3 ./scripts/keep/run.py";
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
			for(const Item& item : mItems)
			{
				if ((int)item.mChecked != pass)
					continue;

				UIListbox::Row listRow;

				listRow.mText = item.mName;
				listRow.mFlags |= UIListbox::Row::Flag_Large;
				if (item.mChecked)
					listRow.mFlags |= UIListbox::Row::Flag_Italic;

				mListbox->mRows.push_back(listRow);
			}
		}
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
