#pragma once
#include "device/sources/source.h"
#include "device/basicdevice.h"

class ConfigFile;
class Curl;

struct NestDevice : BasicDevice
{
	// mValue will be 'target'
	float mCurrent;

	virtual void RefreshFrom(const Device& srcDevice) override
	{
		Device::RefreshFrom(srcDevice);

		const NestDevice& srcNestDevice = (const NestDevice&)srcDevice;
		mCurrent = srcNestDevice.mCurrent;
	}

	virtual void GetUIState(UIState& uiState) const override;
	virtual void EnabledClicked(int propID, UIState& uiState, DeviceMessage& message) override;
	virtual void ValueChanged(int propID, UIState& uiState, DeviceMessage& message) override;

	void UpdateText(UIButton& uiButton) const;
};

class NestSource : public Source
{
public:
	NestSource(const ConfigFile& config);

	virtual Device* CreateDevice() override { return new NestDevice; }
	virtual void Worker_Populate(WorkerData& workerData, std::vector<Device*>& devices) override;

protected:
	virtual bool Worker_HandleMessage(std::shared_ptr<Message> message, WorkerData& workerData) override;

	void Worker_RefreshBearerToken(WorkerData& workerData);
	bool Worker_SetTarget(WorkerData& workerData, const char* deviceID, float target);

private:
	std::string mClientID;
	std::string mClientSecret;
	std::string mRefreshToken;
	std::string mBearerToken;
};
