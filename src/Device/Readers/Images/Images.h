#pragma once
#include "common.h"
#include "Device/Readers/Reader.h"
#include "Device/DeviceFactory.h"
#include "Device/DeviceUI.h"

/*typedef struct _GdkPixbuf GdkPixbuf; // TODO: #pixbuf obviously not very portable
class BufferMJPEG;

class ImageDeviceUI : public DeviceUI
{
public:
	ImageDeviceUI(Device* device);
	~ImageDeviceUI();

	virtual void CreateUIControls(UIFactory* factory, UIState& uiState) override;
	virtual void GetUIState(UIState& uiState) const override;
	virtual void UIStateChanged(int controlID, UIState& uiState, DeviceMessage& message) override;

private:
	BufferMJPEG* mStreamer;
	GdkPixbuf* mPixBuf; // TODO: #pixbuf obviously not very portable
	mutable bool mReportedDimensions = false;
};

class Images : public Reader
{
public:
	static constexpr int Prop_URL      = BaseProp_Num + 0;
	static constexpr int Prop_Width    = BaseProp_Num + 1;
	static constexpr int Prop_Height   = BaseProp_Num + 2;
	static constexpr int Prop_Num      = BaseProp_Num + 3;

	static constexpr int Ctrl_Image    = 0;
	static constexpr int Ctrl_Num      = 1;

	Images();
	virtual DeviceUI* CreateDeviceUI(Device* device) override { return new ImageDeviceUI(device); }

protected:
	virtual bool Read(const HNode& deviceNode, Device* device) override;
	virtual void Worker_UpdateState(Device* device) override;
	virtual bool NeedsSyncUpdate() override { return true; }

private:
	virtual bool Worker_HandleDeviceMessage(DeviceMessage& deviceMessage, DeviceMessageWorkerData& deviceWorkerData, float& outRequeueDelay) override;
};
*/