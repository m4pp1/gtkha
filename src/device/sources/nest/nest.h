#pragma once
#include "device/sources/source.h"
#include "device/device.h"

class ConfigFile;
class Curl;

struct NestDevice : Device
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
	virtual void EnabledClicked(UIState& uiState, DeviceMessage& message) override;
	virtual void ValueChanged(UIState& uiState, DeviceMessage& message) override;

	void UpdateText(UIState& uiState) const;
};

class NestSource : public Source
{
public:
	NestSource(const ConfigFile& config);

	virtual Device* CreateDevice() override { return new NestDevice; }
	virtual void Worker_Populate(WorkerData& workerData, std::vector<Device*>& devices) override;
	virtual Page GetPage() const override { return Page::Light; }

	/*enum class EventType
	{
		SetTarget,
	};*/

protected:
	virtual bool Worker_QueueCallback(DeviceMessage& message, WorkerData& workerData) override;

	void Worker_RefreshBearerToken(WorkerData& workerData);

	friend NestDevice;
	bool Worker_SetTarget(WorkerData& workerData, const char* deviceID, float target);

private:
	std::string mClientID;
	std::string mClientSecret;
	std::string mRefreshToken;
	std::string mBearerToken;
};
