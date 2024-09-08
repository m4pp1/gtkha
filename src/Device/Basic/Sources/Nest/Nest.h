#pragma once
#include "Device/Basic/Sources/Source.h"
#include "Device/Basic/BasicDeviceUI.h"

class ConfigFile;
class Curl;
/*
// EPropID::Value will be target  temp
// Prop_Current   will be current temp (conceptually constant)
class NestDeviceUI : public BasicDeviceUI
{
public:
	NestDeviceUI(Device* device) : BasicDeviceUI(device) {}
	virtual void GetUIState(UIState& uiState) const override;
	virtual void UIStateChanged(int controlID, UIState& uiState, DeviceMessage& message) override;

	void UpdateText(UIButton& uiButton, float current) const;
};

class NestSource : public Source
{
public:
	static constexpr int Prop_Current = BasicProp_Num + 0;
	static constexpr int Prop_Num     = BasicProp_Num + 1;

	NestSource(const SecretsReader& secretsConfig);

	virtual DeviceUI* CreateDeviceUI(Device* device) override { return new NestDeviceUI(device); }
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
*/