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
//   - GetUIState() then copies /that/ to mLabel
//   - this is currently redundant, but if the state is moving out of the DeviceUI, then that's it makes more sense
//

MPDChooserUI::MPDChooserUI(Device* device, MPDModule& mpd)
	: DeviceUI(device)
	, mMPD(mpd)
{
	mHomePath = "/mnt/music"; // TODO: ini
	mCurrPath = mpd.GetLastFolder();
	if (!mCurrPath.length())
		mCurrPath="/";
}

void MPDChooserUI::CreateUIControls(UIFactory* factory, UIState& uiState)
{
	mHomeButton = factory->CreateButton(UIButton::EChildType::Icon, "go-home");
	mPathLabel  = factory->CreateLabel(UILabel::EEllipsize::Start);
	mUpButton   = factory->CreateButton(UIButton::EChildType::Icon, "go-up");

	mHomeButton->mSizeX = mUpButton->mSizeX = UIControl::Auto;
	mHomeButton->mSizeY = mUpButton->mSizeY = UIControl::Auto;

    if (UIBoxContainer::Setup* vertical = new UIBoxContainer::Setup(EOrientation::Vertical))
	{
		if (UIBoxContainer::Setup* top = new UIBoxContainer::Setup(EOrientation::Horizontal))
		{
			top->AddChild(mHomeButton, false, false, 5);
			top->AddChild(mPathLabel,  true,  true,  5);
			top->AddChild(mUpButton,   false, false, 5);
			mTopRow = factory->CreateBoxContainer(top);
		}

		mListbox = factory->CreateListbox();

		mLoadButton = factory->CreateButton(UIButton::EChildType::Text, "Load");
		mLoadButton->mSizeY = UIControl::Auto;

		vertical->AddChild(mTopRow,     false, false, 5);
		vertical->AddChild(mListbox,    true,  true,  5);
		vertical->AddChild(mLoadButton, false, false, 5);
		mVertical = factory->CreateBoxContainer(vertical);
	}

	uiState.mControls.push_back(mHomeButton);
	uiState.mControls.push_back(mPathLabel);
	uiState.mControls.push_back(mUpButton);
    uiState.mControls.push_back(mTopRow);
	uiState.mControls.push_back(mListbox);
	uiState.mControls.push_back(mLoadButton);
	uiState.mControls.push_back(mVertical);

    uiState.mUseExpandPackingInParent = true; // see comment in UIState

	PopulateListbox();
}

void MPDChooserUI::GetUIState(UIState& uiState) const
{
	if (mDirty)
	{
		mDirty = false;

		// copy data to listbox (tbh we probably could have written in there directly)
		mListbox->mDirty = true;
		mListbox->mRows.clear();
		for(const Row& row : mRows)
		{
			UIListbox::Row listRow;
			listRow.mText = row.mName;
			listRow.mLarge = row.mIsDir;
			mListbox->mRows.push_back(listRow);
		}
		mListbox->mScrollIndex = mRowScrollIndex;
	}
}

void MPDChooserUI::UIStateChanged(UIControl* control, UIState& uiState, DeviceMessage& message)
{
	if (control == mHomeButton)
	{
		printf("home\n");

		if (ChangeDirectory(mHomePath.c_str()))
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
	else if (control == mLoadButton)
	{
		printf("load\n");

		mMPD.PlayDirectory(mCurrPath.c_str());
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
	if (DIR* dir = opendir(dirname))
	{
		while(dirent* dirent = readdir(dir))
		{
			const char* name = dirent->d_name;
			bool isDir = (dirent->d_type & DT_DIR);

			if (!strcmp(name, ".") || !strcmp(name, ".."))
				continue;

			Row row;
			row.mName = dirent->d_name;
			row.mIsDir = (dirent->d_type & DT_DIR);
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
