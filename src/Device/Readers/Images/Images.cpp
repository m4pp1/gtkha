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

	// having a known image size is good for layout and optimisation, less so for image quality
	int w = device->mPropertyData[Images::Prop_Width ].GetInt();
	int h = device->mPropertyData[Images::Prop_Height].GetInt();
	const bool hasAlpha = false;
	const int bitsPerSample = 8;
	mPixBuf = gdk_pixbuf_new(GDK_COLORSPACE_RGB, hasAlpha, bitsPerSample, w, h);
	gdk_pixbuf_fill(mPixBuf, 0xffffffff);

	mStreamer = new BufferMJPEG(MJPEG::HostInfo(host, port));
}

ImageDeviceUI::~ImageDeviceUI()
{
    delete mStreamer;

  	g_object_unref(mPixBuf);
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
	uiImage.mPixBuf = mPixBuf;

	if (!mDevice->mValid)
		return; // early out to avoid synchronous connection process blocking startup (it can block the first update instead ;P)

	mStreamer->Update();
	size_t numBytes = 0;
	if (const char* jpeg = mStreamer->GetFrame(numBytes))
	{
		if (GdkPixbufLoader* loader = gdk_pixbuf_loader_new())
		{
			gboolean ok = gdk_pixbuf_loader_write(loader, (guint8*)jpeg, numBytes, NULL);
			gdk_pixbuf_loader_close(loader, NULL); // documentation says close before get_pixbuf

			if (ok)
			{
				if (GdkPixbuf* pixbuf = gdk_pixbuf_loader_get_pixbuf(loader))
				{
					int srcw = gdk_pixbuf_get_width (GDK_PIXBUF(pixbuf));
					int srch = gdk_pixbuf_get_height(GDK_PIXBUF(pixbuf));

					int dstw = gdk_pixbuf_get_width (GDK_PIXBUF(mPixBuf));
					int dsth = gdk_pixbuf_get_height(GDK_PIXBUF(mPixBuf));
					
					float scalex = (float)dstw / (float)srcw;
					float scaley = (float)dsth / (float)srch;

					if (!mReportedDimensions)
					{
						const char* url = mDevice->mPropertyData[Images::Prop_URL].GetString();

						printf("Images: feed %s camera %dx%d\n", url, srcw, srch);
						mReportedDimensions = true;
					}

					gdk_pixbuf_scale(
						pixbuf, 
						mPixBuf, 
						0, 0,
						dstw, dsth,
						0, 0, 
						scalex, scaley, 
						GDK_INTERP_BILINEAR);

					//g_object_unref(pixbuf); // don't free the pixbuf, the loader owns it. free the loader instead
				}
			}
			g_object_unref(loader);
		}
	}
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

constexpr int DefaultWidth  = 320;
constexpr int DefaultHeight = 200;

Images::Images()
	: Reader("image")
{
	mDefs.resize(Prop_Num);
	mDefs[Prop_URL]    = DevicePropertyDef("url",     DevicePropertyDef::EType::String);
	mDefs[Prop_Width]  = DevicePropertyDef("width",   DevicePropertyDef::EType::Int);
	mDefs[Prop_Height] = DevicePropertyDef("height",  DevicePropertyDef::EType::Int);
}

bool Images::Read(const ConfigFile::Section& section, Device* device)
{
	const char* label = section.GetValue("label");
	const char* url = section.GetValue("url");
	const char* width = section.GetValue("width");
	const char* height = section.GetValue("height");

	const char* page = section.GetValue("page");

	if (label && url && page)
	{
		int w = width ? atoi(width) : DefaultWidth;
		int h = height ? atoi(height) : DefaultHeight;

		device->mIniID = label; // is actually serving any purpose?
		device->mPropertyData[Prop_URL].SetString(url);
		device->mPropertyData[Prop_Width].SetInt(w);
		device->mPropertyData[Prop_Height].SetInt(h);
		device->mPage = Page::Static_Find(page);

		return true;
	}
    else assert(false);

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
