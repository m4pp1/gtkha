#include "Modules/Calendar/Sources/CalendarSource.h"

//
//
//

CalendarDeviceUI::CalendarDeviceUI(Device* device, UIFactory* uiFactory)
	: DeviceUI(device, uiFactory)
{
	CalendarDevice* openMeteoDevice = (CalendarDevice*)mDevice;

	const bool frame = true;
	const bool homogeneous = true;
	const int w = 80;

	UIBoxContainer::Setup* hSetup = new UIBoxContainer::Setup(EOrientation::Horizontal, 0, homogeneous);
	for(int i = 0; i < MaxDays; ++i)
	{
		Record& record = mRecords[i];

		record.mTime = uiFactory->CreateLabel(UILabel::EEllipsize::None, true);
		if (!homogeneous) record.mTime->mSizeX.Set(w);

		for(int rowIndex = 0; rowIndex < MaxRows; ++rowIndex)
		{
			record.mRows[rowIndex] = uiFactory->CreateLabel(UILabel::EEllipsize::End, true);
			if (!homogeneous) record.mRows[rowIndex]->mSizeX.Set(w);
		}

		UIBoxContainer::Setup* vSetup = new UIBoxContainer::Setup(EOrientation::Vertical);
		vSetup->AddChild(record.mTime,  false, false, 5);
		for(int rowIndex = 0; rowIndex < MaxRows; ++rowIndex)
			vSetup->AddChild(record.mRows[rowIndex], false, false, 1);
		record.mVertical = uiFactory->CreateBoxContainer(vSetup);

		if (frame)
		{
			UIFrame::Setup* fSetup = new UIFrame::Setup;
			fSetup->AddChild(record.mVertical);
			record.mFrame = uiFactory->CreateFrame(fSetup);

			hSetup->AddChild(record.mFrame, false, false, 5);
		}
		else
			hSetup->AddChild(record.mVertical, false, false, 5);

		// don't add separators if homogeneous; they are also children so get as much space as the records ;P
		if (i != MaxDays - 1 && !homogeneous)
		{
			record.mSeparator = uiFactory->CreateSeparator(EOrientation::Horizontal);
			hSetup->AddChild(record.mSeparator, false, false, 5);
		}
	}

	mHorizontal = uiFactory->CreateBoxContainer(hSetup);
}

void CalendarDeviceUI::CopyDeviceStateToUIControls() const
{
	CalendarDevice* device = (CalendarDevice*)mDevice;
	int lastEventIDInRow[MaxRows];
	for(int rowIndex = 0; rowIndex < MaxRows; ++rowIndex)
		lastEventIDInRow[rowIndex] = -1;

	for(int i = 0; i < MaxDays; ++i)
	{
		// TODO: we're writing to locals from a const method, this is only possible because i've marked the member mutable.
		// really we should be updating the data somewhere else and merely copying it to the controls here.
		Record& record = mRecords[i];

		if (i < device->mDays.size())
		{
			const Day& day = device->mDays[i];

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

//
//
//

CalendarSource::CalendarSource(const SecretsReader& secretsConfig)
	: Source("calendar", secretsConfig)
{
	mClientID     = secretsConfig.GetValue(mName, "ClientID");
	mClientSecret = secretsConfig.GetValue(mName, "ClientSecret");
	mRefreshToken = secretsConfig.GetValue(mName, "RefreshToken");

	if (mClientID.size() && mClientSecret.size() && mRefreshToken.size())
	{
		// yay
	}
	else
		printf("config section missing values\n"); // TODO: better
}

void CalendarSource::Worker_Populate(DeviceMessageWorkerData& workerData, std::vector<Device*>& devices)
{
	assert(mClientID.size() && mClientSecret.size() && mRefreshToken.size());

	CalendarDevice* device = (CalendarDevice*)CreateDevice();
	device->mIniID = "calendar";    // potentially we could allow the user to filter by calendar id, but i doubt that's helpful
	device->mSourceID = "calendar";
	device->mName.Set("calendar");
	devices.push_back(device);

	ReadEvents(mClientID.c_str(), mClientSecret.c_str(), mRefreshToken.c_str(), device->mDays);
}

bool CalendarSource::Worker_HandleDeviceMessage(DeviceMessage& deviceMessage, DeviceMessageWorkerData& deviceWorkerData, float& outRequeueDelay)
{
	assert(false);

	return true;
}
