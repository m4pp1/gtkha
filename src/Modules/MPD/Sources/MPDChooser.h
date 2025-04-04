#pragma once
#include "common.h"
#include "Device/Derived/Sources/Source.h"
#include "Device/BaseClasses/DeviceUI.h"
#include "Modules/MPD/MPDModule.h"

class MPDModule;

class MPDChooserUI : public DeviceUI
{
public:
	MPDChooserUI(Device* device, UIFactory* uiFactory, MPDModule& mpd);

	virtual bool ShouldFillParent() const override { return true; }

	virtual void CopyDeviceStateToUIControls() const override;
	virtual void UIControlStateChangedUpdateDevice(UIControl* control, DeviceMessage& message) override;

private:
	void PopulateListbox(const char* focus = nullptr);
	bool ChangeDirectory(const char* relativePath);

private:
	MPDModule& mMPD;

	std::string mCurrPath;
	struct Row : MPDModule::DirEntry
	{
		static bool comparitor(const Row& a, const Row& b)
		{
			int dirDiff = !a.mIsDir - !b.mIsDir; // negation ensures directories come first
			if (dirDiff)
				return dirDiff < 0;

			int trackDiff = a.mTrack - b.mTrack;
			if (trackDiff)
				return trackDiff < 0;

			return strcmp(a.mName.c_str(), b.mName.c_str()) < 0;
		}

		bool mInDatabase = false;
	};
	std::vector<Row> mRows;
	int mRowScrollIndex = -1;
	mutable bool mDirty = true;

	UIButton*       mHomeButton;
	UILabel*        mPathLabel;
	UIButton*       mUpButton;
	UIBoxContainer* mTopRow;

	UIListbox*      mListbox;

	UIButton*       mScanMPDButton;
	UIButton*       mRefreshButton;
	UIButton*       mLoadButton;
	UIBoxContainer* mBotRow;

	UIBoxContainer* mVertical;
};

struct MPDChooserDevice : public Device
{
	MPDChooserDevice(DeviceFactory* owner) : Device(owner) {}
	
	virtual THash GetType() const override { return 'DCHO'; }
	virtual void Reflect(Reflectable::Data& data) const override
	{
		Device::Reflect(data);
	}
};

class MPDChooserSource : public Source
{
public:
	MPDChooserSource(const SecretsReader& secretsConfig, MPDModule& mpd);

	virtual Device* CreateDevice() override { return new MPDChooserDevice(this); }
	virtual DeviceUI* CreateDeviceUI(Device* device, UIFactory* uiFactory) override { return new MPDChooserUI(device, uiFactory, mMPD); }
	virtual void Worker_Populate(DeviceMessageWorkerData& workerData, std::vector<Device*>& devices) override;
	virtual bool NeedsSyncUpdate() override { return true; }

protected:
	virtual bool Worker_HandleDeviceMessage(DeviceMessage& deviceMessage, DeviceMessageWorkerData& deviceWorkerData, float& outRequeueDelay) override;

private:
	MPDModule& mMPD;
};
