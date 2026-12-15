// abstraction
// - while this is implemented in a module, and the underlying UIControl it creates is declared outside USE_WEBKIT ifdefs
//   there only is an implementation for UIWebView with USE_WEBKIT
// - there isn't an obvious way around this, i don't feel implementing gtk specific controls inside a module would be good
// - i'm assuming we'd have a WebKitUILayoutNode, then buttons would run bangs, eg. !Browser_SetURL x
//   which we'd hook and change our content by setting the URL property, 
//   which GTKUIWebView is monitoring (admittedly not by great means - messaging/smarter binding would be preferable)
// issues
// - when first focus it triggers display corruption, 
//   this seems to match https://bugs.launchpad.net/ubuntu/+source/webkit2gtk/+bug/2037015
//   and the fix of setting WEBKIT_DMABUF_RENDERER_FORCE_SHM=1 helps
//   eg. set it globally or with the launch "WEBKIT_DMABUF_RENDERER_FORCE_SHM=1 ./gtkha" (needs setting in launch.json too).
//   aligning mWebView->mSizeX/Y didn't help, maybe aligning the position might have done
// - can't actually view most of the websites i care about because it fails reports this, then stops producing output
//   "The GStreamer FDK AAC plugin is missing, AAC playback is unlikely to work".
//   i've traced this back to 
//   - https://packages.debian.org/source/stable/fdk-aac # the package providing support, which is on pi
//   - https://packages-picconi.debian.org/sid/armhf/gstreamer1.0-fdkaac/download # it's on arm in sid here
//     https://packages.debian.org/sid/gstreamer1.0-fdkaac # and here (top of page shows sid aliases to 'unstable')
//   - https://packages.debian.org/bookworm/gstreamer1.0-fdkaac # but bookworm only seems to have x86 architectures ('stable')
//   this issue has improved in trixie, where the module exists, though it still isn't especially stable imo

#include "Modules/Browser/WebKit/WebKitUILayoutNode.h"

WebKitUILayoutNode::WebKitUILayoutNode()
	: UILayoutNode()
{
	// ensures UILayoutNode::Main_Tick() is called, which will copy mURL via CopyUIControlToNative() on main thread
	mIsTickable = true;
	mPackingForParent.mFill = true;
}

void WebKitUILayoutNode::InternalCreateControls(UIFactory* uiFactory)
{
	mWebView = uiFactory->CreateWebView();

	UIFrameContainer::Setup setup;
	setup.AddChild(mWebView);
	mFrame = uiFactory->CreateFrameContainer(&setup);

	#ifdef USE_BINDING
	PropertyBinding::Bind(
		this,     &mURL, 
		mWebView, &mWebView->mURL, 
		false);
	#endif		

	mFrame->mParentFill = true;
}

void WebKitUILayoutNode::LoadURL(const char* url)
{
	mFrame->mLabel.Set(""); // clear the label: it consumes space

	mWebView->mURL.Set(url);
	mWebView->mRefresh.Set(true);
}

void WebKitUILayoutNode::Unload()
{
	mFrame->mLabel.Set("Click a link to load browser");

	mWebView->mURL.Set(UIWebView::TerminateURL);
	mWebView->mRefresh.Set(true);
}

void WebKitUILayoutNode::SendKey(uint keyval)
{
	gUIMain->SendKey(mWebView, keyval);
}
