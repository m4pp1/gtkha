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

	if (UIBoxContainer::Setup* top = new UIBoxContainer::Setup(EOrientation::Horizontal))
	{
		top->AddChild(mHomeButton, false, false, 5);
		top->AddChild(mPathLabel,  true,  true,  5);
		top->AddChild(mUpButton,   false, false, 5);
		mTopRow = factory->CreateBoxContainer(top);
	}

	uiState.mControls.push_back(mHomeButton);
	uiState.mControls.push_back(mPathLabel);
	uiState.mControls.push_back(mUpButton);
    uiState.mControls.push_back(mTopRow);
}

void MPDChooserUI::GetUIState(UIState& uiState) const
{
	mPathLabel->mLabel.Set("this is a path");
}

void MPDChooserUI::UIStateChanged(UIControl* control, UIState& uiState, DeviceMessage& message)
{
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
