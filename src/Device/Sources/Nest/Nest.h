#pragma once
#include "Device/Sources/Source.h"
#include "Device/BasicDevice.h"

class ConfigFile;
class Curl;

// EPropID::Value will be target  temp
// Prop_Current   will be current temp (conceptually constant)
struct NestDevice : BasicDevice
{
	static constexpr int Prop_Current = (int)EPropID::Num + 0;
	static constexpr int Prop_Num     = (int)EPropID::Num + 1;

	NestDevice(DeviceFactory* owner, const TDevicePropertyDefArray& defs) : BasicDevice(owner, defs) {}
	virtual void GetUIState(UIState& uiState) const override;
	virtual void UIStateChanged(int propID, UIState& uiState, DeviceMessage& message) override;

	void UpdateText(UIButton& uiButton, float current) const;
};

class NestSource : public Source
{
public:
	NestSource(const ConfigFile& config);

	virtual Device* CreateDevice() override { return new NestDevice(this, mDefs); }
	virtual void Worker_Populate(WorkerData& workerData, std::vector<Device*>& devices) override;

protected:
	virtual bool Worker_HandleMessage(std::shared_ptr<Message> message, WorkerData& workerData) override;

	void Worker_RefreshBearerToken(WorkerData& workerData);
	bool Worker_SetTarget(WorkerData& workerData, const char* deviceID, float target);

private:
	TDevicePropertyDefArray mDefs;

	std::string mClientID;
	std::string mClientSecret;
	std::string mRefreshToken;
	std::string mBearerToken;
};
