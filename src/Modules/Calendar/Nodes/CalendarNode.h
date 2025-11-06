#pragma once
#include "Loader/Layout/Node/UI/UILayoutNode.h"
#include "Modules/Calendar/Calendar.h" // for Day (which aruably should only have refresh scope anyway)

class CalendarUILayoutNode : public UILayoutNode
{
public:
	virtual THash GetType() const override { return 'LCAL'; }
	virtual void Reflect(Reflectable::Data& data) const override {}

	CalendarUILayoutNode();

protected:
	virtual void InternalCreateControls(UIFactory* uiFactory) override;
	virtual void Worker_InternalRefresh() override;
	virtual void ManuallyCopyNonPropertyDataToUIControls() override;

private:
	static const size_t MaxDays = 7;
	static const size_t MaxRows = 3; // otherwise we'll keep extending and push the gutter off the bottom >_<

	std::vector<Day> mDays;

	UIBoxContainer* mHorizontal;
	struct Record
	{
		UILabel* mTime;
		UILabel* mRows[MaxRows];
		UISeparator* mSeparator; // in the absence of a grid, this looks ok

		UIBoxContainer* mVertical;

		UIFrameContainer* mFrame;
	};
	Record mRecords[MaxDays];
};
