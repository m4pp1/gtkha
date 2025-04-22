#pragma once
#include "common.h"
#include "Device/Derived/Sources/Source.h"
#include "Device/BaseClasses/DeviceUI.h"
#include "Modules/Media/MediaModule.h"

class MPDModule;

class MediaChooserUI : public DeviceUI
{
public:
	MediaChooserUI(Device* device, UIFactory* uiFactory, MediaModule& media);

	virtual bool ShouldFillParent() const override { return true; }

	virtual void CopyDeviceStateToUIControls() const override;
	virtual void UIControlStateChangedUpdateDevice(UIControl* control, DeviceMessage& message) override;

private:
	void PopulateListbox(const char* focus = nullptr);
	bool ChangeDirectory(const char* relativePath);

private:
	MediaModule& mMedia;

	std::string mCurrPath;
	struct Row : MediaDatabaseModule::DirEntry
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

struct MediaChooserDevice : public Device
{
	MediaChooserDevice(DeviceFactory* owner) : Device(owner) {}
	
	virtual THash GetType() const override { return 'DCHO'; }
	virtual void Reflect(Reflectable::Data& data) const override
	{
		Device::Reflect(data);
	}
};

class MediaChooserSource : public Source
{
public:
	MediaChooserSource(const SecretsReader& secretsConfig, MediaModule& media);

	virtual Device* CreateDevice() override { return new MediaChooserDevice(this); }
	virtual DeviceUI* CreateDeviceUI(Device* device, UIFactory* uiFactory) override { return new MediaChooserUI(device, uiFactory, mMedia); }
	virtual void Worker_Populate(DeviceMessageWorkerData& workerData, std::vector<Device*>& devices) override;
	virtual bool NeedsSyncUpdate() override { return true; }

protected:
	virtual bool Worker_HandleDeviceMessage(DeviceMessage& deviceMessage, DeviceMessageWorkerData& deviceWorkerData, float& outRequeueDelay) override;

private:
	MediaModule& mMedia;
};
