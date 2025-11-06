#pragma once
#include "common.h"
#include "Loader/Layout/Node/UI/UILayoutNode.h"

class MediaModule;

class MediaMainUILayoutNode : public UILayoutNode
{
public:
	virtual THash GetType() const override { return 'LMPD'; }
	virtual void Reflect(Reflectable::Data& data) const override {}

	MediaMainUILayoutNode();

protected:
	virtual void InternalCreateControls(UIFactory* uiFactory) override;
	virtual void ManuallyCopyNonPropertyDataToUIControls() override;
	virtual void UIEvent(UIControl* control, UINodeMessage& outMessage) override;

private:
	MediaModule&    mMedia;

	UILabel*        mLabelPre;
	UILabel*        mLabelMain;
	UILabel*        mLabelPost;
	UISlider*       mSeekBar;
	UIButton*       mButtonPrev;
	UIToggleButton* mButtonPlay;
	UIButton*       mButtonNext;
	UIButton*       mButtonStop;

	UIBoxContainer* mVertical;
	UIBoxContainer* mTopRow;
	UIBoxContainer* mBotRow;
};
