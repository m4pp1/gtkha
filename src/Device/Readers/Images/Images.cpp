#include "Device/Readers/Images/Images.h"
#include "Device/DeviceMessage.h"
#include "Device/Page.h"
#include "Device/UIState.h"
#include "Util/MJPEG.h"
#include <gdk-pixbuf/gdk-pixbuf.h> // TODO: #pixbuf obviously not very portable

const bool ImagesNoisy = false;

//
//
//

ImageDeviceUI::ImageDeviceUI(Device* device)
    : DeviceUI(device) 
{
	std::string url = device->mPropertyData[Images::Prop_URL].GetString();
	char* host = const_cast<char*>(url.c_str());
	int port = 80;
	char* delimit = strchr(host, ':');
	if (delimit)
	{
		port = atoi(delimit + 1);
		*delimit = 0;
	}

    mStreamer = new BufferMJPEG(MJPEG::HostInfo(host, port));
}

ImageDeviceUI::~ImageDeviceUI()
{
    delete mStreamer;
}

void ImageDeviceUI::CreateUIControls(UIState& uiState)
{
	uiState.mControls.resize(Images::Ctrl_Num);
	uiState.mControls[Images::Ctrl_Image] = new UIImage;

	//UIImage& uiImage = uiState.Image(Images::Ctrl_Image);
}

void ImageDeviceUI::GetUIState(UIState& uiState) const
{
	// read properties

	// update ui
	UIImage& uiImage = uiState.Image(Images::Ctrl_Image);
	uiImage.mVisible = true;
	uiImage.mEnabled = mDevice->mValid;
    //uiImage.mLabel = mDevice->mPrettyName;

    #if 1
    mStreamer->Update();
    size_t numBytes = 0;
    if (const char* jpeg = mStreamer->GetFrame(numBytes))
    {
        if (GdkPixbufLoader* loader = gdk_pixbuf_loader_new())
        {
            if (gboolean ok = gdk_pixbuf_loader_write(loader, (guint8*)jpeg, numBytes, NULL))
            {
                if (GdkPixbuf* pixbuf = gdk_pixbuf_loader_get_pixbuf(loader))
                {
                    uiImage.mPixBuf = pixbuf;
                }
            }
            gdk_pixbuf_loader_close(loader, NULL);
        }
    }
    #else
    uiImage.mPixBuf = gdk_pixbuf_new(GDK_COLORSPACE_RGB, false, 8, 64, 64); // TODO: #pixbuf obviously not very portable
    gdk_pixbuf_fill(uiImage.mPixBuf, 0xffffffff);
    // TODO: resolve allocation scope, should it remain and we copy into it (eg. with gdk_pixbuf_scale())
    #endif
}

void ImageDeviceUI::UIStateChanged(int propID, UIState& uiState, DeviceMessage& message)
{
    #if 0
	assert(propID == Images::Prop_Enabled);

	// read ui

	// update other ui elements

	// update device property
    #endif
}

//
//
//

Images::Images()
	: Reader("image")
{
    mDefs.resize(Prop_Num);
    mDefs[Prop_URL] = DevicePropertyDef("url",  DevicePropertyDef::EType::String);
}

bool Images::Read(const ConfigFile::Section& section, Device* device)
{
	const char* label = section.GetValue("label");
	const char* url = section.GetValue("url");
	const char* page = section.GetValue("page");

	if (label && url && page)
	{
		device->mIniID = label; // is actually serving any purpose?
		device->mPropertyData[Prop_URL].SetString(url);
		device->mPage = Page::Static_Find(page);

		return true;
	}

	return false;

}

void Images::Worker_UpdateState(Device* device)
{
	// no state to update
}

bool Images::Worker_HandleMessage(std::shared_ptr<Message> message, WorkerData& workerData)
{
    #if 0    
	DeviceMessage& deviceMessage = (DeviceMessage&)*message.get();

	assert(deviceMessage.mChangedPropID == Prop_Enabled);

	Device* buttonDevice = deviceMessage.mDevice;

	std::string cmd = buttonDevice->mPropertyData[Prop_ClickCmd].GetString();

	if (ImagesNoisy == false)
		cmd += " > /dev/null";

	int ret = system(cmd.c_str());

	if (ImagesNoisy)
		printf("Images: click: %s returned %d\n", cmd.c_str(), ret);
    #endif

	return true;
}
