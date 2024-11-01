#include "Modules/Calendar/Sources/CalendarSource.h"

//
//
//

CalendarDeviceUI::CalendarDeviceUI(Device* device, UIFactory* uiFactory)
	: DeviceUI(device, uiFactory)
{
	CalendarDevice* openMeteoDevice = (CalendarDevice*)mDevice;

	UIBoxContainer::Setup* hSetup = new UIBoxContainer::Setup(EOrientation::Horizontal);
	for(int i = 0; i < MaxDays; ++i)
	{
		Record& record = mRecords[i];

		int w = 80;

		record.mTime = uiFactory->CreateLabel(UILabel::EEllipsize::None, true);
		record.mTime->mSizeX.Set(w);

		record.mState = uiFactory->CreateLabel(UILabel::EEllipsize::End, true);
		record.mState->mSizeX.Set(w);

		UIBoxContainer::Setup* vSetup = new UIBoxContainer::Setup(EOrientation::Vertical);
		vSetup->AddChild(record.mTime,  false, false, 5);
		vSetup->AddChild(record.mState, false, false, 5);
		record.mVertical = uiFactory->CreateBoxContainer(vSetup);

		hSetup->AddChild(record.mVertical, false, false, 5);
	}

	mHorizontal = uiFactory->CreateBoxContainer(hSetup);
}

void CalendarDeviceUI::CopyDeviceStateToUIControls() const
{
	CalendarDevice* device = (CalendarDevice*)mDevice;

	for(int i = 0; i < MaxDays; ++i)
	{
		// TODO: we're writing to locals from a const method, this is only possible because i've marked the member mutable.
		// really we should be updating the data somewhere else and merely copying it to the controls here.
		Record& record = mRecords[i];

		if (i < device->mDays.size())
		{
			const Day& day = device->mDays[i];

			record.mTime->mLabel.Set(day.mDateText.c_str());

			char events[512] = { 0 };
			const size_t numEvents = std::min(day.mEvents.size(), (size_t)MaxEvents);
			for(int e = 0; e < numEvents; e++)
			{
				const Event& event = day.mEvents[e];
				strcat(events, event.mName.c_str());
				if (e != numEvents - 1)
					strcat(events, "\n");
			}
			record.mState->mLabel.Set(events);
		}
		else
		{
			record.mTime->mLabel.Set("no data");
			record.mState->mLabel.Set("");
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
