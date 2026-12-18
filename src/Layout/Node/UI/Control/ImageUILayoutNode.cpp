#include "Layout/Node/UI/Control/ImageUILayoutNode.h"
#include "Util/MJPEG.h"
#include "Util/Profile.h"
#include <gdk-pixbuf/gdk-pixbuf.h> // TODO: #pixbuf obviously not very portable

constexpr bool DebugCamera = false;

ImageUILayoutNode::ImageUILayoutNode()
	: UILayoutNode()
{
	// our caller checks mIsTickable, so we need to set it here
	mIsTickable = true;
	mIsDynamic = true;

	const float FPS = 20.0f;
	mUpdateFrequency = 1.0f / FPS;
}

ImageUILayoutNode::~ImageUILayoutNode()
{
	delete mStreamer;

	if (mPixBuf)
		g_object_unref(mPixBuf);
}

void ImageUILayoutNode::InternalCreateControls(UIFactory* uiFactory)
{
	mImage = uiFactory->CreateImage();

	std::string url = mURL.Get();
	char* host = const_cast<char*>(url.c_str());
	int port = 80;
	char* delimit = strchr(host, ':');
	if (delimit)
	{
		port = atoi(delimit + 1);
		*delimit = 0;
	}

	// having a known image size is good for layout and optimisation, less so for image quality
	int w = mWidth.Get();
	int h = mHeight.Get();
	const bool hasAlpha = false;
	const int bitsPerSample = 8;
	mPixBuf = gdk_pixbuf_new(GDK_COLORSPACE_RGB, hasAlpha, bitsPerSample, w, h);
	gdk_pixbuf_fill(mPixBuf, 0xffffffff);

	mStreamer = new BufferMJPEG(MJPEG::HostInfo(host, port));
}

void ImageUILayoutNode::Worker_InternalRefresh()
{
	std::lock_guard<std::mutex> lock(mPixBufMutex);

	const bool enableLogging = false;
	const int muteFlag = enableLogging ? 0 : ProfileBlock::Flag_Mute;
	ProfileBlock streamer("ImageUILayoutNode", muteFlag);

	const bool processAllPendingFrames = true; // else we'll start lagging
	{
		ProfileBlock streamer("mStreamer->Update", ProfileBlock::Flag_NoLineBreak | muteFlag);
		mStreamer->Update(processAllPendingFrames);
	}
	size_t numBytes = 0;
	bool gotImage = false;
	if (const char* jpeg = mStreamer->GetFrame(numBytes))
	{
		if (GdkPixbufLoader* loader = gdk_pixbuf_loader_new())
		{
			gboolean ok;
			
			{
				ProfileBlock streamer("load", ProfileBlock::Flag_NoLineBreak | muteFlag);

				ok = gdk_pixbuf_loader_write(loader, (guint8*)jpeg, numBytes, NULL);
				gdk_pixbuf_loader_close(loader, NULL); // documentation says close before get_pixbuf
			}

			if (ok)
			{
				ProfileBlock streamer("pixbuf", ProfileBlock::Flag_NoLineBreak | muteFlag);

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
						const char* url = mURL.Get();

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

					mNumFramesWithoutImage = 0;
					gotImage = true;
				}
			}
			g_object_unref(loader);
		}
	}

	if (!gotImage)
	{
		// connect is not perfect, so wait a few frames before we show pink
		++mNumFramesWithoutImage;
		if (mNumFramesWithoutImage < 10)
		{
			if (DebugCamera)
				printf("%s: no image from camera for %d ticks\n", mURL.Get(), mNumFramesWithoutImage);
		}
		else
			gdk_pixbuf_fill(mPixBuf, 0xff00ffff);
	}
}

void ImageUILayoutNode::ManuallyCopyNonPropertyDataToUIControls()
{
	if (mPixBufMutex.try_lock())
	{
		// if the mutex is available, nothing is writing to it: so we can copy
		gUIMain->CopyToImage(*mImage, mPixBuf);

		mPixBufMutex.unlock();
	}
}
