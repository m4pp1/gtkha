#pragma once
#include "Device/Derived/Basic/Sources/Source.h"
#include "Device/Derived/Basic/BasicDeviceUI.h"

class ConfigFile;
class Curl;

// EPropID::Value will be target  temp
// Prop_Current   will be current temp (conceptually constant)
class NestDeviceUI : public BasicDeviceUI
{
public:
	NestDeviceUI(Device* device, UIFactory* uiFactory) : BasicDeviceUI(device, uiFactory) {}
	virtual void CopyDeviceStateToUIControls() const override;
	virtual void UIControlStateChangedUpdateDevice(UIControl* control, DeviceMessage& message) override;

	void UpdateText(UIButton& uiButton, float current) const;
};

struct NestDevice : BasicDevice
{
	NestDevice(DeviceFactory* owner) : BasicDevice(owner) {}

	FloatPropertyData mCurrent = FloatPropertyData(0.0f);

	virtual THash GetType() const override { return 'DNES'; }
	virtual void Reflect(Reflectable::Data& data) const override
	{
		BasicDevice::Reflect(data);
		_Add(data, "current", &mCurrent);
	}
};

class NestSource : public Source
{
public:
	NestSource(const SecretsReader& secretsConfig);

	virtual Device* CreateDevice() override { return new NestDevice(this); }
	virtual DeviceUI* CreateDeviceUI(Device* device, UIFactory* uiFactory) override { return new NestDeviceUI(device, uiFactory); }
	virtual void Worker_Populate(DeviceMessageWorkerData& workerData, std::vector<Device*>& devices) override;
	virtual float GetSendDelay() const override;

protected:
	virtual bool Worker_HandleDeviceMessage(DeviceMessage& deviceMessage, DeviceMessageWorkerData& deviceWorkerData, float& outRequeueDelay) override;

	void Worker_RefreshBearerToken(DeviceMessageWorkerData& workerData);
	bool Worker_SetTarget(DeviceMessageWorkerData& workerData, const char* deviceID, float target);

private:
	std::string mClientID;
	std::string mClientSecret;
	std::string mRefreshToken;
	std::string mBearerToken;
};
