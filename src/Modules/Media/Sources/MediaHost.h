#pragma once
#include "common.h"
#include "Loader/Layout/Node/UI/UILayoutNode.h"
#include "Util/Exec.h"

class MediaModule;

// 'host' window is where we'll 'embed' the video player
// - in cases where an external player is overlaid, 
//   this is just a holder node which can be used to get hold of the area to overlay
//   and so we can identify which stack page our player is contained by
class MediaHostUILayoutNode : public UILayoutNode
{
public:
	virtual THash GetType() const override { return 'LMHO'; }
	virtual void Reflect(Reflectable::Data& data) const override {}

	MediaHostUILayoutNode();

	unsigned long GetWindowID() const;

protected:
	// UILayoutNode
	virtual void InternalCreateControls(UIFactory* uiFactory) override;
	virtual void ManuallyCopyNonPropertyDataToUIControls() override;
	virtual void UIEvent(UIControl* control, UINodeMessage& outMessage) override;

private:
	static MediaHostUILayoutNode* gThis;
	static int Bang_DebugLog(const char* args, Exec::TStringArray* outStrings);

private:
	MediaModule& mMedia;
	UIScrollableContainer* mScrollable;
};
