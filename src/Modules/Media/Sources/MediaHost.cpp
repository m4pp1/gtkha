#include "Modules/Media/Sources/MediaHost.h"
#include "Modules/Media/MediaModule.h"

//
//
//

// - i'd thought we need the frame to consume area, but it's seems to work ok without it
//   and (when mpv embedding works) the frame contents is trashed the moment we embed
//   so it's not really worth having it
// - however, if we can find a better type, then we might want to use it here in place of frame
//#define USE_FRAME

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
#ifdef USE_FRAME
	unsigned long widRoot  = gUIMain->GetWindowID(mControls[0]);
	unsigned long widFrame = gUIMain->GetWindowID(mControls[1]);

	return widFrame;
#else
	return gUIMain->GetWindowID(mControls[0]);
#endif	
}

// irritatingly we can't just log in PostAttach(), as we might not be the focussed stack page
// so implement a trigger mechanism we can tie to some button so we can manually trigger it
int MediaHostUILayoutNode::Bang_DebugLog(const char* args, Exec::TStringArray* outStrings)
{
	UIControl* rootControl = gThis->mControls[0];
	gUIMain->DebugLogDimensions(rootControl);

	return 0;
}

void MediaHostUILayoutNode::InternalCreateControls(UIFactory* uiFactory)
{
#ifdef USE_FRAME
	UIFrameContainer* frame = uiFactory->CreateFrameContainer();
	frame->mLabel.Set("No media playing");
	frame->mParentFill = true;
#else
	// we don't (currently) need any controls
#endif	
}

void MediaHostUILayoutNode::ManuallyCopyNonPropertyDataToUIControls()
{
	// consequently there's nothing to copy
}

void MediaHostUILayoutNode::UIEvent(UIControl* control, UINodeMessage& message)
{
	// and no input requirement
}
