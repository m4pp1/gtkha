#pragma once
#include "common.h"
#define NEW_MEDIACHOOSER

#ifdef NEW_MEDIACHOOSER
#include "Loader/Layout/Node/UI/UILayoutNode.h"
#else
#include "Device/Derived/Sources/Source.h"
#include "Device/BaseClasses/DeviceUI.h"
#endif
#include "Modules/Media/MediaModule.h"

//class MediaModule;

#ifdef NEW_MEDIACHOOSER
class MediaChooserUILayoutNode : public UILayoutNode
{
public:
	// UILayoutNode derives Reflectable, so we need these.
	// - generally Reflectable means we can do binding, so it feels like this isn't wasted, we just don't currently use it
	// - also deriving UINode directly would mean no UINodeMessage handler
	virtual THash GetType() const override { return 'LMED'; }
	virtual void Reflect(Reflectable::Data& data) const override {}
	// strictly we should implement LayoutNode::Layout_GetType() but almost nothing uses it now

	MediaChooserUILayoutNode();

protected:
	virtual void InternalCreateControls(UIFactory* uiFactory) override;
	virtual bool CopyUIControlsToProperties() override { return true; } // listbox assert hack, see elsewhere
	virtual void CopyPropertiesToUIControls() const override;
	virtual void UIEvent(UIControl* control, UINodeMessage& outMessage) override;

private:
#else
class MediaChooserUI : public DeviceUI
{
public:
	MediaChooserUI(Device* device, UIFactory* uiFactory, MediaModule& media);

	virtual bool ShouldFillParent() const override { return true; }

	virtual void CopyDeviceStateToUIControls() const override;
	virtual void UIControlStateChangedUpdateDevice(UIControl* control, DeviceMessage& message) override;
#endif

private:
	void PopulateListbox(const char* focus = nullptr);
	bool ChangeDirectory(const char* relativePath);

private:
	MediaModule& mMedia;

	std::string mCurrPath;
	typedef MediaDatabaseModule::DirEntry Row;
	std::vector<Row> mRows;
	int mRowScrollIndex = -1;
	mutable bool mDirty = true;

	UIButton*       mHomeButton;
	UILabel*        mPathLabel;
	UIButton*       mUpButton;
	UIBoxContainer* mTopRow;

	UIListbox*      mListbox;

	UIButton*       mScanDatabaseButton;
	UIButton*       mRefreshButton;
	UIButton*       mLoadButton;
	UIBoxContainer* mBotRow;

	UIBoxContainer* mVertical;
};

#ifdef NEW_MEDIACHOOSER
#else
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
#endif