#include "Modules/Media/Sources/MediaChooser.h"
#include "Modules/Media/MediaModule.h"
#include <unistd.h>
#include <dirent.h>

//
// TODO:
// - we still have some abstraction problems here, but at least
//   - we're not using gtk directly as we did in the original Chooser implementation, 
//     due to the immaturity of my ui abstraction at the time
//   - we've split up the bulk of the directory iteration work from the underlying ui
// - code placement:
//   most of the logic is managed in the DeviceUI implementation, generally this would be done via device messages to the Source.
//   Sources should really be stateless, so that doesn't fit well.
//   it's probably better off in the Device, though ours is currently empty.
//   a problem there is we'd generally indicate what has changed via Message.mChangedProperty, 
//   but our Device wouldn't have things like HomeButton and iirc the DeviceUI is not available in the Source
// - list management:
//   - PopulateListbox() writes mRows[] etc
//   - CopyDeviceStateToUIControls() then copies /that/ to mLabel
//   - this is currently redundant, but if the state is moving out of the DeviceUI, then that's it makes more sense
//

const char* ScanRequestText = "Scan";
const char* ScanBusyText = "(scanning)";

MediaChooserUILayoutNode::MediaChooserUILayoutNode()
	: UILayoutNode()
	, mMedia(ModuleRegistry::Static_FindRef<MediaModule>())
{
	mIsDynamic = true;
	mPackingForParent.mFill = true;
}

void MediaChooserUILayoutNode::InternalCreateControls(UIFactory* uiFactory)
{
	MediaModule& media(mMedia); // cruft to reduce change
	mCurrPath = media.GetLastFolder();
	if (!mCurrPath.length())
		mCurrPath="/";

	mHomeButton = uiFactory->CreateButton(UIButton::EChildType::Icon, "go-home");
	mPathLabel  = uiFactory->CreateLabel(UILabel::EEllipsize::Start);
	mUpButton   = uiFactory->CreateButton(UIButton::EChildType::Icon, "go-up");

	mHomeButton->mSizeX = mUpButton->mSizeX = UIControl::Auto;
	mHomeButton->mSizeY = mUpButton->mSizeY = UIControl::Auto;

	{
		UIBoxContainer::Setup vertical(5);
		{
			UIBoxContainer::Setup top;
			top.AddChild(mHomeButton, false, false, 0);
			top.AddChild(mPathLabel,  true,  true,  5);
			top.AddChild(mUpButton,   false, false, 0);
			mTopRow = uiFactory->CreateBoxContainer(EOrientation::Horizontal, &top);
		}

		mListbox = uiFactory->CreateListbox();

		{
			UIBoxContainer::Setup bot;

			mScanDatabaseButton = uiFactory->CreateButton(UIButton::EChildType::Text, ScanRequestText);
			mScanDatabaseButton->mSizeY = UIControl::Auto;

			mRefreshButton = uiFactory->CreateButton(UIButton::EChildType::Text, "Refresh");
			mRefreshButton->mSizeY = UIControl::Auto;

			mLoadButton = uiFactory->CreateButton(UIButton::EChildType::Text, "Load");
			mLoadButton->mSizeY = UIControl::Auto;

			bot.AddChild(mScanDatabaseButton, false, false, 0);
			bot.AddChild(mRefreshButton,      false, false, 5);
			bot.AddChild(mLoadButton,         true,  true,  0);
			mBotRow = uiFactory->CreateBoxContainer(EOrientation::Horizontal, &bot);
		}

		vertical.AddChild(mTopRow,     false, false, 0);
		vertical.AddChild(mListbox,    true,  true,  0);
		vertical.AddChild(mBotRow,     false, false, 0);
		mVertical = uiFactory->CreateBoxContainer(EOrientation::Vertical, &vertical);
		mVertical->mDebugName = "vertical";
	}

	mVertical->mParentFill = true;

	PopulateListbox();
}

void MediaChooserUILayoutNode::Worker_InternalRefresh()
{
	if (mMedia.HasDatabase())
	{
		std::string status;
		bool scanBusy = false;

		if (mMedia.GetDatabase().Worker_GetStatus(status))
		{
			printf("MediaChooserUILayoutNode::Worker_InternalRefresh() - %s\n", status.c_str());

			// we could set some status text here too
			// but for an incremental scan, it just shows a constant number anyway
			// and the text is really too big for a button
			scanBusy = true;
		}
		else
		{
			//printf("MediaChooserUILayoutNode::Worker_InternalRefresh()\n");
		}

		{
			std::lock_guard<std::recursive_mutex> lock(mDataMutex);

			if (mScanRequestState == EScanRequestState::Busy && !scanBusy)
				mScanRequestState = EScanRequestState::WaitingToPresent;

			mScanBusy = scanBusy;
			mHadRefresh = true;
		}
	}
}

void MediaChooserUILayoutNode::ManuallyCopyNonPropertyDataToUIControls()
{
	if (mMedia.HasDatabase())
	{
		if (mScanBusy)
		{
			mScanDatabaseButton->mLabel.Set(ScanBusyText);
			mScanDatabaseButton->mEnabled = false;
		}
		else
		{
			mScanDatabaseButton->mLabel.Set(ScanRequestText);
			mScanDatabaseButton->mEnabled = mHadRefresh;

			if (mScanRequestState == EScanRequestState::WaitingToPresent)
			{
				mScanRequestState = EScanRequestState::Idle;
				PopulateListbox();
			}
		}
	}
	else
	{
		mScanDatabaseButton->mEnabled = false;
	}

	if (mDirty)
	{
		mDirty = false;

		// copy data to listbox (tbh we probably could have written in there directly)
		mListbox->mDirty = true;
		mListbox->mRows.clear();
		int i = 0;
		for(const Row& row : mRows)
		{
			UIListbox::Row listRow;
			listRow.mText = row.mName;
			if (row.mIsDir)
				listRow.mFlags |= UIListbox::Row::Flag_Large;
			if (row.mInDatabase == false)
				listRow.mFlags |= UIListbox::Row::Flag_Italic;
			mListbox->mRows.push_back(listRow);
			++i;
		}
		mListbox->mScrollIndex = mRowScrollIndex;
	}
}

void MediaChooserUILayoutNode::UIEvent(UIControl* control, UINodeMessage& outMessage)
{
	if (control == mHomeButton)
	{
		printf("home\n");

		const char* homePath = mMedia.GetRootFolder().c_str();
		if (ChangeDirectory(homePath))
			PopulateListbox();
	}
	else if (control == mUpButton)
	{
		printf("up\n");

		std::string focus;
		if (const char* tail = strrchr(mCurrPath.c_str(), '/'))
			focus = (tail + 1);

		if (ChangeDirectory(".."))
			PopulateListbox(focus.length() ? focus.c_str() : nullptr);
	}
	else if (control == mListbox)
	{
		const int rowIndex = mListbox->mSelected;
		printf("listbox %d\n", rowIndex);
		PopulateListbox(nullptr);

		if (rowIndex < 0 || rowIndex > mRows.size())
		{
			assertm(false, "invalid scroll row");
			return;
		}

		const Row& row = mRows[rowIndex];
		if (row.mIsDir)
		{
			const char* name = row.mName.c_str();
			if (ChangeDirectory(name))
				PopulateListbox();
			else
				printf("%s: failed to chdir\n", name);
		}
	}
	else if (control == mScanDatabaseButton)
	{
		mScanRequestState = EScanRequestState::Busy;
		mMedia.GetDatabase().Rescan(mCurrPath);
	}
	else if (control == mRefreshButton)
	{
		PopulateListbox();
	}
	else if (control == mLoadButton)
	{
		printf("load\n");

		#if 0
		// legacy
		mMedia.PlayDirectory(mCurrPath.c_str());
		#else
		// new (bit weird)
		std::vector<MediaDatabaseModule::DirEntry> entries;
		for(const Row& row : mRows)
			if (row.mInDatabase)
				entries.push_back(row);
		mMedia.GetPlayer().PlayFiles(entries);
		mMedia.ConfigChanged();
		#endif
	}

	// call our implementation to update the listbox contents.
	// having the call here avoids us having to set mIsDynamic in ctor
	// - which is what ImageUILayoutNode does (tbh: hackily, it doesn't need to be Refreshable)
	// - however this is 1/ cleaner 2/ less laggy
	// EDIT: we now do set mIsDynamic, but the instant repaint is still nice
	ManuallyCopyNonPropertyDataToUIControls();

	// don't call Worker_HandleMessage()
    outMessage.mChangedControl = nullptr;
}

void MediaChooserUILayoutNode::PopulateListbox(const char* focus)
{
	mRows.clear();
	mRowScrollIndex = -1;
	mDirty = true;

	const char* dirname = mCurrPath.c_str();

	std::vector<MediaDatabaseModule::DirEntry> dbEntries;
	mMedia.ReadDirectory(mCurrPath, dbEntries);

	if (DIR* dir = opendir(dirname))
	{
		while(dirent* dirent = readdir(dir))
		{
			const char* name = dirent->d_name;
			bool isDir = (dirent->d_type & DT_DIR);

			if (!strcmp(name, ".") || !strcmp(name, ".."))
				continue;

			assert(name);
			Row row;
			row.mName = name;
			row.mIsDir = isDir;
			row.mInDatabase = false;
			
			if (mMedia.HasDatabase())
			{
				// if we specified a database, then we'll assume we want to use one
				// and only take scanned data from it
				std::string stlName(name);
				for(const MediaDatabaseModule::DirEntry& dbEntry : dbEntries)
					if (dbEntry.mName == stlName)
					{
						row = dbEntry;
					}
			}
			else
			{
				// otherwise, we'll take the data we'll just 'fix' the data we see
				// from the local filesystem to behave as if it's local files
				row.mInDatabase = true;
				row.mURI = std::string(dirname) + "/" + row.mName;
				row.mURIType = MediaDatabaseModule::DirEntry::EURIType::Local;
			}
			mRows.push_back(row);
		}
		std::sort(mRows.begin(), mRows.end(), Row::comparitor);

		if (focus)
			for(int rowIndex = 0; rowIndex < mRows.size(); rowIndex++)
				if (mRows[rowIndex].mName == focus)
					mRowScrollIndex = rowIndex;

		closedir(dir);
	}
	else
		printf("MediaChooserUI: opendir(%s) failed\n", dirname);

	mPathLabel->mLabel.Set(mCurrPath);
}

bool MediaChooserUILayoutNode::ChangeDirectory(const char* relativePath)
{
	bool ok = false;

	char oldDir[512];
	getcwd(oldDir, sizeof(oldDir));

	std::string tryDir;
	if (*relativePath == '/')
		tryDir = relativePath;
	else
		tryDir = mCurrPath + "/" + relativePath;

	if (chdir(tryDir.c_str()) == 0)
	{
		// get the updated path after the chdir()
		char newDir[512];
		getcwd(newDir, sizeof(newDir));

		mCurrPath = newDir;

		// restore old directory
		chdir(oldDir);

		ok = true;
	}

	return ok;
}
