#pragma once
#include "common.h"
#include "Device/Readers/Reader.h"
#include "Device/DeviceFactory.h"
#include "Device/DeviceUI.h"

typedef struct _GdkPixbuf GdkPixbuf; // TODO: #pixbuf obviously not very portable
class BufferMJPEG;

class ImageDeviceUI : public DeviceUI
{
public:
	ImageDeviceUI(Device* device);
	~ImageDeviceUI();

	virtual void CreateUIControls(UIFactory* factory, UIState& uiState) override;
	virtual void GetUIState(UIState& uiState) const override;
	virtual void UIStateChanged(UIControl* control, UIState& uiState, DeviceMessage& message) override;

private:
	UIImage* mImage;

	BufferMJPEG* mStreamer;
	GdkPixbuf* mPixBuf; // TODO: #pixbuf obviously not very portable
	mutable bool mReportedDimensions = false;
};

struct Image : public Device
{
	Image(DeviceFactory* owner) : Device(owner) {}

	static const int DefaultWidth  = 320;
	static const int DefaultHeight = 200;

	FixedStringPropertyData mURL;
	IntPropertyData         mWidth  = IntPropertyData(DefaultWidth);
	IntPropertyData         mHeight = IntPropertyData(DefaultHeight);

    virtual THash GetType() const override { return 'RIMG'; }
    virtual void Reflect(PropReflectData& data) const override
    {
		// eek, how: mDefs[Prop_Name].ClrFlagMask(PropertyDef::Flag_Mandatory); [see Prop_Text declaration]
        data.Add(PropertyDef("url",    PropertyType::FixedString, offsetof(Image, mURL),    sizeof(mURL ),  PropertyDef::Flag_Mandatory));
        data.Add(PropertyDef("width",  PropertyType::Int,         offsetof(Image, mWidth),  sizeof(mWidth)  ));
        data.Add(PropertyDef("height", PropertyType::Int,         offsetof(Image, mHeight), sizeof(mHeight) ));
    }
};

class Images : public Reader
{
public:
	Images();
	virtual Device* CreateDevice() override { return new Image(this); }
	virtual DeviceUI* CreateDeviceUI(Device* device) override { return new ImageDeviceUI(device); }

protected:
	virtual bool Read(const HNode& deviceNode, Device* device) override;
	virtual void Worker_UpdateState(Device* device) override;
	virtual bool NeedsSyncUpdate() override { return true; }

private:
	virtual bool Worker_HandleDeviceMessage(DeviceMessage& deviceMessage, DeviceMessageWorkerData& deviceWorkerData, float& outRequeueDelay) override;
};
