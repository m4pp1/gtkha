#include "Modules/OpenMeteo/Sources/OpenMeteo.h"
#include "Device/DeviceMessage.h"
#include "Device/DeviceMessageWorkerData.h"
#include "Util/JsonBuf.h"
#include "Util/Curl.h"

//
//
//

OpenMeteoDeviceUI::OpenMeteoDeviceUI(Device* device, UIFactory* uiFactory)
	: DeviceUI(device, uiFactory)
{
	OpenMeteoDevice* openMeteoDevice = (OpenMeteoDevice*)mDevice;

	mLabel = uiFactory->CreateLabel();
}

void OpenMeteoDeviceUI::CopyDeviceStateToUIControls() const
{
	OpenMeteoDevice* device = (OpenMeteoDevice*)mDevice;

	//DeviceUI::CopyDeviceStateToUIControls();

	mLabel->mLabel.Set("woo!");
}

void OpenMeteoDeviceUI::UIControlStateChangedUpdateDevice(UIControl* control, DeviceMessage& message)
{
	assert(false);
}

//
//
//

OpenMeteoSource::OpenMeteoSource(const SecretsReader& secretsConfig)
	: Source("openMeteo", secretsConfig)
{
	const char* secretsSection = "Weather"; // generally mName

	if (const char* value = secretsConfig.GetValue(secretsSection, "latitude"))
		mLong = atof(value);

	if (const char* value = secretsConfig.GetValue(secretsSection, "longitude"))
		mLat = atof(value);
}

// TODO: really this should probably be a Reader, but currently Modules can only produce Sources
void OpenMeteoSource::Worker_Populate(DeviceMessageWorkerData& workerData, std::vector<Device*>& devices)
{
	assert(mLong && mLat);

	OpenMeteoDevice* device = (OpenMeteoDevice*)CreateDevice();
	device->mIniID = "weather";
	device->mSourceID = "weather";
	device->mName.Set("weather");
	devices.push_back(device);
}

bool OpenMeteoSource::Worker_HandleDeviceMessage(DeviceMessage& deviceMessage, DeviceMessageWorkerData& deviceWorkerData, float& outRequeueDelay)
{
	assert(false);

	return true;
}
