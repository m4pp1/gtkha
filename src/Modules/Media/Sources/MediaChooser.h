#pragma once
#include "common.h"
#include "Loader/Layout/Node/UI/UILayoutNode.h"
#include "Modules/Media/MediaModule.h"

class MediaChooserUILayoutNode : public UILayoutNode
{
public:
	// UILayoutNode derives Reflectable, so we need these.
	// - generally Reflectable means we can do binding, so it feels like this isn't wasted, we just don't currently use it
	// - also deriving UINode directly would mean no UINodeMessage handler
	virtual THash GetType() const override { return 'LMED'; }
	virtual void Reflect(Reflectable::Data& data) const override {}
	// strictly we should implement LayoutNode::Layout_GetType() but almost nothing uses it now

	MediaChooserUILayoutNode();

protected:
	virtual void InternalCreateControls(UIFactory* uiFactory) override;
	virtual void ManuallyCopyNonPropertyDataToUIControls() override;
	virtual void UIEvent(UIControl* control, UINodeMessage& outMessage) override;
	virtual void Worker_InternalRefresh() override;

private:
	void PopulateListbox(const char* focus = nullptr);
	bool ChangeDirectory(const char* relativePath);

private:
	MediaModule& mMedia;

	std::string mCurrPath;
	typedef MediaDatabaseModule::DirEntry Row;
	std::vector<Row> mRows;
	int mRowScrollIndex = -1;
	mutable bool mDirty = true;

	enum class EScanRequestState
	{
		Idle,
		Busy,
		WaitingToPresent,
	};

	EScanRequestState mScanRequestState = EScanRequestState::Idle;
	bool mScanBusy = false;
	bool mHadRefresh = false;

	UIButton*       mHomeButton;
	UILabel*        mPathLabel;
	UIButton*       mUpButton;
	UIBoxContainer* mTopRow;

	UIListbox*      mListbox;

	UIButton*       mScanDatabaseButton;
	UIButton*       mRefreshButton;
	UIButton*       mLoadButton;
	UIBoxContainer* mBotRow;

	UIBoxContainer* mVertical;
};
