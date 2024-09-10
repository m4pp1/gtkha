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

	virtual void CreateUIControls(UIFactory* factory, UIState& uiState) override;
	virtual void GetUIState(UIState& uiState) const override;
	virtual void UIStateChanged(UIControl* control, UIState& uiState, DeviceMessage& message) override;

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
    virtual void Reflect(PropReflectData& data) const override
    {
		Device::Reflect(data);
        data.Add(PropertyDef("playing", PropertyType::Bool, offsetof(MPDMainDevice, mPlaying), sizeof(mPlaying)));
    }
};

class MPDMainSource : public Source
{
public:
	static constexpr int Ctrl_LabelPre   = 0;
	static constexpr int Ctrl_LabelMain  = 1;
	static constexpr int Ctrl_LabelPost  = 2;
	static constexpr int Ctrl_SeekBar    = 3;
	static constexpr int Ctrl_ButtonPrev = 4;
	static constexpr int Ctrl_ButtonPlay = 5;
	static constexpr int Ctrl_ButtonNext = 6;

	static constexpr int Ctrl_Vertical   = 7;
	static constexpr int Ctrl_TopRow     = 8;
	static constexpr int Ctrl_BotRow     = 9;

	static constexpr int Ctrl_Num        = 10;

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
