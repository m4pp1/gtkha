#include "Modules/MPD/Sources/MPDChooser.h"
#include "Modules/MPD/MPDModule.h"
#include "Device/DeviceMessage.h"

//
//
//

void MPDChooserUI::CreateUIControls(UIFactory* factory, UIState& uiState)
{
	mHomeButton = factory->CreateButton(UIButton::EChildType::Icon, "go-home");
	mPathLabel  = factory->CreateLabel();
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
}

void MPDChooserUI::GetUIState(UIState& uiState) const
{
	mPathLabel->mLabel.Set("this is a path");

	mListbox->mRows.clear();
	for(int i = 0; i < 64; ++i)
	{
		char text[64];
		sprintf(text, "woo yay %d", i);

		UIListbox::Row row;
		row.mText = text;
		row.mLarge = ((i % 2) == 0);
		mListbox->mRows.push_back(row);
	}
	mListbox->mDirty = mDirty;
	mDirty = false;
}

void MPDChooserUI::UIStateChanged(UIControl* control, UIState& uiState, DeviceMessage& message)
{
	if (control == mHomeButton)
	{
		printf("home\n");
	}
	else if (control == mUpButton)
	{
		printf("up\n");
	}
	else if (control == mListbox)
	{
		printf("listbox %d\n", mListbox->mSelected);
	}
	else if (control == mLoadButton)
	{
		printf("load\n");
	}

	// don't call Worker_HandleMessage()
    message.mChangedProperty = DeviceMessage::PropNone;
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
        //device->mPlaying.mValue = false; // unused at time of writing, but retaining

        devices.push_back(device);
    }
}

bool MPDChooserSource::Worker_HandleDeviceMessage(DeviceMessage& deviceMessage, DeviceMessageWorkerData& deviceWorkerData, float& outRequeueDelay)
{
	assert(false);
    return true; // while this shouldn't get called in the first place, returning false will just lead to more problems
}
