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
	ImageDeviceUI(Device* device, UIFactory* uiFactory);
	~ImageDeviceUI();

	virtual void CopyDeviceStateToUIControls() const override;
	virtual void UIControlStateChangedUpdateDevice(UIControl* control, DeviceMessage& message) override;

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
	virtual void Reflect(Reflectable::Data& data) const override
	{
		Device::Reflect(data);
		data.Find("label")->mFlags &= ~PropertyDef::Flag_ConfigMandatory;

		_Add(data, "url",    &mURL,    PropertyDef::Flag_ConfigMandatory);
		_Add(data, "width",  &mWidth);
		_Add(data, "height", &mHeight);
	}
};

class Images : public Reader
{
public:
	Images();
	virtual Device* CreateDevice() override { return new Image(this); }
	virtual DeviceUI* CreateDeviceUI(Device* device, UIFactory* uiFactory) override { return new ImageDeviceUI(device, uiFactory); }

protected:
	virtual bool Read(const HNode& deviceNode, Device* device) override;
	virtual void Worker_UpdateState(Device* device) override;
	virtual bool NeedsSyncUpdate() override { return true; }

private:
	virtual bool Worker_HandleDeviceMessage(DeviceMessage& deviceMessage, DeviceMessageWorkerData& deviceWorkerData, float& outRequeueDelay) override;
};
