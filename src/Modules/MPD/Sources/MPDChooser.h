#pragma once
#include "common.h"
#include "Device/Basic/Sources/Source.h"
#include "Device/DeviceUI.h"

class MPDModule;

class MPDChooserUI : public DeviceUI
{
public:
	MPDChooserUI(Device* device, MPDModule& mpd);

	virtual void CreateUIControls(UIFactory* factory, UIState& uiState) override;
	virtual void GetUIState(UIState& uiState) const override;
	virtual void UIStateChanged(UIControl* control, UIState& uiState, DeviceMessage& message) override;

private:
	void PopulateListbox(const char* focus = nullptr);
	bool ChangeDirectory(const char* relativePath);

private:
	MPDModule& mMPD;

	std::string mHomePath;
	std::string mCurrPath;
	struct Row
	{
		static bool comparitor(const Row& a, const Row& b)
		{
			if ((int)a.mIsDir < (int)b.mIsDir)
				return false;

			return strcmp(a.mName.c_str(), b.mName.c_str()) < 0;
		}

		std::string mName;
		bool mIsDir = false;
	};
	std::vector<Row> mRows;
	int mRowScrollIndex = -1;
	mutable bool mDirty = true;

	UIButton*       mHomeButton;
	UILabel*        mPathLabel;
	UIButton*       mUpButton;
	UIBoxContainer* mTopRow;

	UIListbox*      mListbox;

	UIButton*       mLoadButton;

	UIBoxContainer* mVertical;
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
