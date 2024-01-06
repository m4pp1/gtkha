#pragma once
#include "sources/source.h"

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
  virtual void EnabledClicked(UIState& uiState) override;
  virtual void ValueChanged(UIState& uiState) override;
};

class NestSource : public Source
{
public:
  NestSource(const ConfigFile& config, Curl& curl, JsonBuf& jsonBuf);

  virtual Device* CreateDevice() override { return new NestDevice; }
  virtual void Populate(WorkerData& workerData, std::vector<Device*>& devices) override;
  virtual Page GetPage() const override { return Page::Light; }

  enum class EventType
  {
  	SetTarget,
  };

protected:
	virtual bool QueueCallback(SourceMessage& message, WorkerData& workerData) override;

	void RefreshBearerToken(WorkerData& workerData);

	friend NestDevice;
	bool SetTarget(WorkerData& workerData, const char* deviceID, float target);

private:
	std::string mClientID;
	std::string mClientSecret;
	std::string mRefreshToken;
	std::string mBearerToken;
};
