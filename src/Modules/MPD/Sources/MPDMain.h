#pragma once
#include "common.h"
#include "Device/Basic/Sources/Source.h"
#include "Device/DeviceUI.h"

class MPDModule;

class MPDMainUI : public DeviceUI
{
public:
	MPDMainUI(Device* device, MPDModule& mpd)
		: DeviceUI(device)
		, mMPD(mpd)
	{
	}

	MPDModule& mMPD;

	virtual void CreateUIControls(UIFactory* factory) override;
	virtual bool UseExpandPackingInParent() const override { return true; }
	
	virtual void GetUIState() const override;
	virtual void UIStateChanged(UIControl* control, DeviceMessage& message) override;

	UILabel*        mLabelPre;
	UILabel*        mLabelMain;
	UILabel*        mLabelPost;
	UISlider*       mSeekBar;
	UIButton*       mButtonPrev;
	UIToggleButton* mButtonPlay;
	UIButton*       mButtonNext;

	UIBoxContainer* mVertical;
	UIBoxContainer* mTopRow;
	UIBoxContainer* mBotRow;
};

struct MPDMainDevice : public Device
{
	MPDMainDevice(DeviceFactory* owner) : Device(owner) {}
	
	BoolPropertyData mPlaying = BoolPropertyData(false);

	virtual THash GetType() const override { return 'DMPD'; }
	virtual void Reflect(Reflectable::Data& data) const override
	{
		Device::Reflect(data);
		_Add(data, "playing", &mPlaying);
	}
};

class MPDMainSource : public Source
{
public:
	MPDMainSource(const SecretsReader& secretsConfig, MPDModule& mpd);

	virtual Device* CreateDevice() override { return new MPDMainDevice(this); }
	virtual DeviceUI* CreateDeviceUI(Device* device) override { return new MPDMainUI(device, mMPD); }
	virtual void Worker_Populate(DeviceMessageWorkerData& workerData, std::vector<Device*>& devices) override;
	virtual bool NeedsSyncUpdate() override { return true; }

protected:
	virtual bool Worker_HandleDeviceMessage(DeviceMessage& deviceMessage, DeviceMessageWorkerData& deviceWorkerData, float& outRequeueDelay) override;

private:
	MPDModule& mMPD;
};
