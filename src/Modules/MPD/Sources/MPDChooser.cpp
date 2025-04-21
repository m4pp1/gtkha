#include "Modules/MPD/Sources/MPDChooser.h"
#include "Modules/MPD/MPDModule.h"
#include "Device/DeviceMessage.h"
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

MPDChooserUI::MPDChooserUI(Device* device, UIFactory* uiFactory, MPDModule& mpd)
	: DeviceUI(device, uiFactory)
	, mMPD(mpd)
{
	mCurrPath = mpd.GetLastFolder();
	if (!mCurrPath.length())
		mCurrPath="/";

	mHomeButton = uiFactory->CreateButton(UIButton::EChildType::Icon, "go-home");
	mPathLabel  = uiFactory->CreateLabel(UILabel::EEllipsize::Start);
	mUpButton   = uiFactory->CreateButton(UIButton::EChildType::Icon, "go-up");

	mHomeButton->mSizeX = mUpButton->mSizeX = UIControl::Auto;
	mHomeButton->mSizeY = mUpButton->mSizeY = UIControl::Auto;

    if (UIBoxContainer::Setup* vertical = new UIBoxContainer::Setup(EOrientation::Vertical))
	{
		if (UIBoxContainer::Setup* top = new UIBoxContainer::Setup(EOrientation::Horizontal))
		{
			top->AddChild(mHomeButton, false, false, 5);
			top->AddChild(mPathLabel,  true,  true,  5);
			top->AddChild(mUpButton,   false, false, 5);
			mTopRow = uiFactory->CreateBoxContainer(top);
		}

		mListbox = uiFactory->CreateListbox();

		if (UIBoxContainer::Setup* bot = new UIBoxContainer::Setup(EOrientation::Horizontal))
		{
			mScanMPDButton = uiFactory->CreateButton(UIButton::EChildType::Text, "Scan");
			mScanMPDButton->mSizeY = UIControl::Auto;

			mRefreshButton = uiFactory->CreateButton(UIButton::EChildType::Text, "Refresh");
			mRefreshButton->mSizeY = UIControl::Auto;

			mLoadButton = uiFactory->CreateButton(UIButton::EChildType::Text, "Load");
			mLoadButton->mSizeY = UIControl::Auto;

			bot->AddChild(mScanMPDButton, false, false, 5);
			bot->AddChild(mRefreshButton, false, false, 5);
			bot->AddChild(mLoadButton,    true,  true,  5);
			mBotRow = uiFactory->CreateBoxContainer(bot);
		}

		vertical->AddChild(mTopRow,     false, false, 5);
		vertical->AddChild(mListbox,    true,  true,  5);
		vertical->AddChild(mBotRow,     false, false, 5);
		mVertical = uiFactory->CreateBoxContainer(vertical);
	}

	PopulateListbox();
}

// #mpd-deviation: this is an unusual implementation as it copies from this->mRows[] to this->mListbox.
// a more consistent implementation would be to store mRows (actually: all state) in the Device.
void MPDChooserUI::CopyDeviceStateToUIControls() const
{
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

void MPDChooserUI::UIControlStateChangedUpdateDevice(UIControl* control, DeviceMessage& message)
{
	if (control == mHomeButton)
	{
		printf("home\n");

		const char* homePath = mMPD.GetRootFolder().c_str();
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
	else if (control == mScanMPDButton)
	{
		// - since our choose browses the filesystem, instead of the database
		//   we'd ideally have something which shows both, but having a scan option will suffice for now.
		// - for the same reason, there's no point having a refresh button currently
		// - you can follow the progress of a database scan with:
		//   journalctl -u mpd -f
		
		std::string cmd = "mpc update ";
		cmd.append("\"");
		cmd.append(mCurrPath);
		cmd.append("\"");

		// work is queued in the background
		printf("%s\n", cmd.c_str());
		system(cmd.c_str());
	}
	else if (control == mRefreshButton)
	{
		PopulateListbox();
	}
	else if (control == mLoadButton)
	{
		printf("load\n");

		// legacy
		mMPD.PlayDirectory(mCurrPath.c_str());

		// new (bit weird)
		std::vector<MPDModule::DirEntry> entries;
		for(const Row& row : mRows)
			if (row.mInDatabase)
				entries.push_back(row);
		mMPD.PlayFiles(entries);
	}

	// don't call Worker_HandleMessage()
    message.mChangedProperty = DeviceMessage::PropNone;
}

void MPDChooserUI::PopulateListbox(const char* focus)
{
	mRows.clear();
	mRowScrollIndex = -1;
	mDirty = true;

	const char* dirname = mCurrPath.c_str();

	std::vector<MPDModule::DirEntry> mpdEntries;
	mMPD.ReadDirectory(dirname, mpdEntries);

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
	
			std::string stlName(name);
			for(const MPDModule::DirEntry& mpdEntry : mpdEntries)
				if (mpdEntry.mName == stlName)
				{
					row.mInDatabase = true;
					row.mTrack = mpdEntry.mTrack;
					row.mID = mpdEntry.mID;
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
		printf("mpd: opendir(%s) failed\n", dirname);

	mPathLabel->mLabel.Set(mCurrPath);
}

bool MPDChooserUI::ChangeDirectory(const char* relativePath)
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

//
//
//

MPDChooserSource::MPDChooserSource(const SecretsReader& secretsConfig, MPDModule& mpd)
    : Source("chooser", secretsConfig)
    , mMPD(mpd)
{
}

void MPDChooserSource::Worker_Populate(DeviceMessageWorkerData& workerData, std::vector<Device*>& devices)
{
    if (mMPD.IsConnected())
    {
    	MPDChooserDevice* device = (MPDChooserDevice*)CreateDevice();
    	device->mIDInt = 0;
        device->mSourceID = "chooser";   // handle to identify Device (unused here)
        device->mIniID = "chooser";      // we'll match against this in the ini file
    	device->mName.Set("chooser");    // label (unused here)

        devices.push_back(device);
    }
}

bool MPDChooserSource::Worker_HandleDeviceMessage(DeviceMessage& deviceMessage, DeviceMessageWorkerData& deviceWorkerData, float& outRequeueDelay)
{
	assert(false);
    return true; // while this shouldn't get called in the first place, returning false will just lead to more problems
}
