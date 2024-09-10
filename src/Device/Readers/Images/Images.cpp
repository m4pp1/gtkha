#include "Device/Readers/Images/Images.h"
#include "Device/DeviceMessage.h"
#include "Util/MJPEG.h"
#include <gdk-pixbuf/gdk-pixbuf.h> // TODO: #pixbuf obviously not very portable

const bool ImagesNoisy = false;

//
//
//

ImageDeviceUI::ImageDeviceUI(Device* device)
	: DeviceUI(device)
{
	Image* image = (Image*)device;

	std::string url = image->mURL.Get();
	char* host = const_cast<char*>(url.c_str());
	int port = 80;
	char* delimit = strchr(host, ':');
	if (delimit)
	{
		port = atoi(delimit + 1);
		*delimit = 0;
	}

	// having a known image size is good for layout and optimisation, less so for image quality
	int w = image->mWidth.Get();
	int h = image->mHeight.Get();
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

void ImageDeviceUI::CreateUIControls(UIFactory* factory, UIState& uiState)
{
	mImage = factory->CreateImage();
	uiState.mControls.push_back(mImage);
}

void ImageDeviceUI::GetUIState(UIState& uiState) const
{
	// read properties
	Image* image = (Image*)mDevice;

	// update ui
	UIImage& uiImage = *mImage;
	//uiImage.mLabel = mDevice->mPrettyName;
	uiImage.mPixBuf = mPixBuf;

	if (!mDevice->mValid)
		return; // early out to avoid synchronous connection process blocking startup (it can block the first update instead ;P)

	const bool processAllPendingFrames = true; // else we'll start lagging
	mStreamer->Update(processAllPendingFrames);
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
						const char* url = image->mURL.Get();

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

void ImageDeviceUI::UIStateChanged(UIControl* control, UIState& uiState, DeviceMessage& message)
{
	assert(false);
}

//
//
//


Images::Images()
	: Reader("image")
{
}

bool Images::Read(const HNode& deviceNode, Device* device)
{
	#ifdef READER_SERIALIZE_PROPERTIES
	// TODO: add a defaults mechanism
	//DEFAULTS_IN_DEFS:if (device->Property(Prop_Width ).GetInt() == 0)
	//DEFAULTS_IN_DEFS:	device->Property(Prop_Width ).SetInt(DefaultWidth );
	//DEFAULTS_IN_DEFS:if (device->Property(Prop_Height).GetInt() == 0)
	//DEFAULTS_IN_DEFS:	device->Property(Prop_Height).SetInt(DefaultHeight);

	return true;
	#else
	const char* url = deviceNode.GetValue("url");
	const char* width = deviceNode.GetValue("width");
	const char* height = deviceNode.GetValue("height");

	if (url)
	{
		int w = width ? atoi(width) : DefaultWidth;
		int h = height ? atoi(height) : DefaultHeight;

		device->mPropertyData[Prop_URL].SetString(url);
		device->mPropertyData[Prop_Width].SetInt(w);
		device->mPropertyData[Prop_Height].SetInt(h);

		return true;
	}
    else assert(false);

	return false;
	#endif
}

void Images::Worker_UpdateState(Device* device)
{
	// no state to update
}

bool Images::Worker_HandleDeviceMessage(DeviceMessage& deviceMessage, DeviceMessageWorkerData& deviceWorkerData, float& outRequeueDelay)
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
