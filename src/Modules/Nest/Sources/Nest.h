#pragma once
#include "Device/Source/Source.h"
#include "Device/Basic/BasicDeviceUI.h"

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
	FixedStringPropertyData mSuffix; //v2:

	virtual THash GetType() const override { return 'DNES'; }
	virtual void Reflect(Reflectable::TypeInfo& data) const override
	{
		BasicDevice::Reflect(data);
		_Add(data, "current", &mCurrent);
		_Add(data, "suffix", &mSuffix); //v2:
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

	//v2: new interface used by BasicDeviceUILayoutNode to reduce need for specialization present in NestDeviceUI
	virtual bool UI_GetSliderRanges(float& outMin, float& outMax, float& outStep) const override;
	virtual PropertyData* UI_GetLabelSuffixPropertyFor(Device& device) const override;
	virtual void UI_ChangedDeviceProperty(Device& device, DeviceMessage& message) const override;

protected:
	virtual bool Worker_HandleDeviceMessage(DeviceMessage& deviceMessage, DeviceMessageWorkerData& deviceWorkerData, float& outRequeueDelay) override;

	void Worker_RefreshBearerToken(DeviceMessageWorkerData& workerData);
	bool Worker_SetTarget(DeviceMessageWorkerData& workerData, const char* deviceID, float target);

private:
	void UpdateDeviceEnabled(NestDevice& nestDevice) const; // v2: this could be a Device method, but feels more consistent to handle here

	std::string mClientID;
	std::string mClientSecret;
	std::string mRefreshToken;
	std::string mProjectID;
	
	std::string mBearerToken;
};
