#pragma once
#include "common.h"
#include "Device/Derived/Sources/Source.h"
#include "Device/BaseClasses/DeviceUI.h"

class MediaModule;

class MediaMainUI : public DeviceUI
{
public:
	MediaMainUI(Device* device, UIFactory* uiFactory, MediaModule& media);

	MediaModule& mMedia;

	virtual bool ShouldFillParent() const override { return true; }
	
	virtual void CopyDeviceStateToUIControls() const override;
	virtual void UIControlStateChangedUpdateDevice(UIControl* control, DeviceMessage& message) override;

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

struct MediaMainDevice : public Device
{
	MediaMainDevice(DeviceFactory* owner) : Device(owner) {}
	
	BoolPropertyData mPlaying = BoolPropertyData(false);

	virtual THash GetType() const override { return 'DMPD'; }
	virtual void Reflect(Reflectable::Data& data) const override
	{
		Device::Reflect(data);
		_Add(data, "playing", &mPlaying);
	}
};

class MediaMainSource : public Source
{
public:
	MediaMainSource(const SecretsReader& secretsConfig, MediaModule& media);

	virtual Device* CreateDevice() override { return new MediaMainDevice(this); }
	virtual DeviceUI* CreateDeviceUI(Device* device, UIFactory* uiFactory) override { return new MediaMainUI(device, uiFactory, mMedia); }
	virtual void Worker_Populate(DeviceMessageWorkerData& workerData, std::vector<Device*>& devices) override;
	virtual bool NeedsSyncUpdate() override { return true; }

protected:
	virtual bool Worker_HandleDeviceMessage(DeviceMessage& deviceMessage, DeviceMessageWorkerData& deviceWorkerData, float& outRequeueDelay) override;

private:
	MediaModule& mMedia;
};
