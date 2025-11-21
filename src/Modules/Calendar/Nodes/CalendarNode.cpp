#include "Modules/Calendar/Nodes/CalendarNode.h"
#include "Modules/Calendar/CalendarModule.h"

//
//
//

CalendarUILayoutNode::CalendarUILayoutNode()
	: UILayoutNode()
{
	mIsDynamic = true;
}

void CalendarUILayoutNode::InternalCreateControls(UIFactory* uiFactory)
{
	const bool frame = true;
	const bool homogeneous = true;
	const int w = 80;

	UIBoxContainer::Setup hSetup(0, homogeneous);
	for(int i = 0; i < MaxDays; ++i)
	{
		Record& record = mRecords[i];

		record.mTime = uiFactory->CreateLabel(UILabel::EEllipsize::None, EAlignment::Center);
		if (!homogeneous) record.mTime->mSizeX.Set(w);

		for(int rowIndex = 0; rowIndex < MaxRows; ++rowIndex)
		{
			record.mRows[rowIndex] = uiFactory->CreateLabel(UILabel::EEllipsize::End, EAlignment::Center);
			if (!homogeneous) record.mRows[rowIndex]->mSizeX.Set(w);
		}

		UIBoxContainer::Setup vSetup;
		vSetup.AddChild(record.mTime,  false, false, 5);
		for(int rowIndex = 0; rowIndex < MaxRows; ++rowIndex)
			vSetup.AddChild(record.mRows[rowIndex], false, false, 1);
		record.mVertical = uiFactory->CreateBoxContainer(EOrientation::Vertical, &vSetup);

		if (frame)
		{
			UIFrameContainer::Setup fSetup;
			fSetup.AddChild(record.mVertical);
			record.mFrame = uiFactory->CreateFrameContainer(&fSetup);

			hSetup.AddChild(record.mFrame, true, true, 5);
		}
		else
			hSetup.AddChild(record.mVertical, true, true, 5);

		// don't add separators if homogeneous; they are also children so get as much space as the records ;P
		if (i != MaxDays - 1 && !homogeneous)
		{
			record.mSeparator = uiFactory->CreateSeparator(EOrientation::Horizontal);
			hSetup.AddChild(record.mSeparator, false, false, 5);
		}
	}

	mHorizontal = uiFactory->CreateBoxContainer(EOrientation::Horizontal, &hSetup);

	mPackingForParent.mFill = true;
	mHorizontal->mParentFill = true;
}

void CalendarUILayoutNode::Worker_InternalRefresh()
{
	CalendarModule& mod = ModuleRegistry::Static_FindRef<CalendarModule>();
	const CalendarModule::Details& details = mod.GetDetails();

	std::vector<Day> days;
	ReadEvents(
		details.mClientID.c_str(), 
		details.mClientSecret.c_str(), 
		details.mRefreshToken.c_str(), 
		days);

	{
		std::lock_guard<std::recursive_mutex> lock(mDataMutex);

		mDays = days;
	}
}

void CalendarUILayoutNode::ManuallyCopyNonPropertyDataToUIControls()
{
	int lastEventIDInRow[MaxRows];
	for(int rowIndex = 0; rowIndex < MaxRows; ++rowIndex)
		lastEventIDInRow[rowIndex] = -1;

	for(int i = 0; i < MaxDays; ++i)
	{
		const Record& record = mRecords[i];

		if (i < mDays.size())
		{
			const Day& day = mDays[i];

			record.mTime->mLabel.Set(day.mDateText.c_str());

			const size_t numEvents = std::min(day.mEvents.size(), (size_t)MaxRows);

			// track what we've used
			bool rowUsed[MaxRows], eventUsed[MaxRows];
			memset(rowUsed, 0, sizeof(rowUsed));
			memset(eventUsed, 0, sizeof(eventUsed));

			// pass 1: search for (multi-day) events which match the previous days use
			for(int eventIndex = 0; eventIndex < numEvents; ++eventIndex)
			{
				const Event& event = day.mEvents[eventIndex];

				// was this event id previously used on any row
				for(int rowIndex = 0; rowIndex < MaxRows; rowIndex++)
					if (lastEventIDInRow[rowIndex] == event.mID)
					{
						record.mRows[rowIndex]->mLabel.Set(event.mName);
						rowUsed[rowIndex] = true;
						eventUsed[eventIndex] = true;

						break;
					}
			}

			// pass 2: add remaining events first come first served
			for(int eventIndex = 0; eventIndex < numEvents; ++eventIndex)
			{
				const Event& event = day.mEvents[eventIndex];

				if (eventUsed[eventIndex])
					continue;

				for(int rowIndex = 0; rowIndex < MaxRows; ++rowIndex)
					if (!rowUsed[rowIndex])
					{
						record.mRows[rowIndex]->mLabel.Set(event.mName);

						rowUsed[rowIndex] = true;
						lastEventIDInRow[rowIndex] = event.mID;

						eventUsed[eventIndex] = true;

						break;
					}
			}

			// clear unused elements of eventLockingRow[]
			for(int rowIndex = 0; rowIndex < MaxRows; ++rowIndex)
				if (!rowUsed[rowIndex])
				{
					record.mRows[rowIndex]->mLabel.Set("");

					lastEventIDInRow[rowIndex] = -1;
				}
		}
		else
		{
			record.mTime->mLabel.Set("no data");

			for(int rowIndex = 0; rowIndex < MaxRows; ++rowIndex)
				record.mRows[rowIndex]->mLabel.Set("");
		}
	}
}
