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
	// we don't (currently) need any controls
}

void MediaHostUILayoutNode::ManuallyCopyNonPropertyDataToUIControls()
{
	// consequently there's nothing to copy
}

void MediaHostUILayoutNode::UIEvent(UIControl* control, UINodeMessage& message)
{
	// and no input requirement
}
