#pragma once
#include "common.h"
#include "Device/Basic/Sources/Source.h"
#include "Device/DeviceUI.h"

class MPDModule;

class MPDChooserUI : public DeviceUI
{
public:
	MPDChooserUI(Device* device, MPDModule& mpd)
		: DeviceUI(device)
		, mMPD(mpd)
	{
	}

	MPDModule& mMPD;

	virtual void CreateUIControls(UIFactory* factory, UIState& uiState) override;
	virtual void GetUIState(UIState& uiState) const override;
	virtual void UIStateChanged(UIControl* control, UIState& uiState, DeviceMessage& message) override;

	UIButton*       mHomeButton;
	UILabel*        mPathLabel;
	UIButton*       mUpButton;
	UIBoxContainer* mTopRow;


	/*UILabel*        mLabelPre;
	UILabel*        mLabelMain;
	UILabel*        mLabelPost;
	UISlider*       mSeekBar;
	UIButton*       mButtonPrev;
	UIToggleButton* mButtonPlay;
	UIButton*       mButtonNext;

	UIBoxContainer* mVertical;
	UIBoxContainer* mTopRow;
	UIBoxContainer* mBotRow;*/
};

struct MPDChooserDevice : public Device
{
	MPDChooserDevice(DeviceFactory* owner) : Device(owner) {}
	
	//BoolPropertyData mPlaying = BoolPropertyData(false);

	virtual THash GetType() const override { return 'DCHO'; }
	virtual void Reflect(Reflectable::Data& data) const override
	{
		Device::Reflect(data);
		//_Add(data, "playing", &mPlaying);
	}
};

class MPDChooserSource : public Source
{
public:
	MPDChooserSource(const SecretsReader& secretsConfig, MPDModule& mpd);

	virtual Device* CreateDevice() override { return new MPDChooserDevice(this); }
	virtual DeviceUI* CreateDeviceUI(Device* device) override { return new MPDChooserUI(device, mMPD); }
	virtual void Worker_Populate(DeviceMessageWorkerData& workerData, std::vector<Device*>& devices) override;
	virtual bool NeedsSyncUpdate() override { return true; }

protected:
	virtual bool Worker_HandleDeviceMessage(DeviceMessage& deviceMessage, DeviceMessageWorkerData& deviceWorkerData, float& outRequeueDelay) override;

private:
	MPDModule& mMPD;
};
