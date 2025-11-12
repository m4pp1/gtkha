#include "Modules/Media/Sources/MediaHost.h"
#include "Modules/Media/MediaModule.h"

//
//
//

MediaHostUILayoutNode* MediaHostUILayoutNode::gThis = nullptr;

MediaHostUILayoutNode::MediaHostUILayoutNode()
	: UILayoutNode()
	, mMedia(ModuleRegistry::Static_FindRef<MediaModule>())
{
	mIsTickable = true;

	gThis = this;
	Exec::RegisterBang("mediahost_debuglog", Bang_DebugLog);
}

unsigned long MediaHostUILayoutNode::GetWindowID() const
{
	return gUIMain->GetWindowID(mScrollable);
}

// irritatingly we can't just log in PostAttach(), as we might not be the focussed stack page
// so implement a trigger mechanism we can tie to some button so we can manually trigger it
int MediaHostUILayoutNode::Bang_DebugLog(const char* args, Exec::TStringArray* outStrings)
{
	UIControl* rootControl = gThis->mControls[0];
	gUIMain->DebugLogDimensions(rootControl);

	return 0;
}

// our outer Linear doesn't create a GtkWidgets with a GdkWindow
void MediaHostUILayoutNode::InternalCreateControls(UIFactory* uiFactory)
{
	// create a frame, so we have something with some area
	UIFrameContainer* frame = uiFactory->CreateFrameContainer();
	#if 0 // this is nice in theory, but mpv window corrupts the text
	frame->mLabel.Set("No media playing");
	#endif
	frame->mParentFill = true;

	// and wrap it in a widget which we know does create a GdkWindow
	UIScrollableContainer::Setup setup(false, true);
	setup.AddChild(frame);

	mScrollable = uiFactory->CreateScrollableContainer(&setup);
	mScrollable->mParentFill = true;
}

void MediaHostUILayoutNode::ManuallyCopyNonPropertyDataToUIControls()
{
	// consequently there's nothing to copy
}

void MediaHostUILayoutNode::UIEvent(UIControl* control, UINodeMessage& message)
{
	// and no input requirement
}
