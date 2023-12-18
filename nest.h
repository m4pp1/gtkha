#pragma once
#include "source.h"

class ConfigFile;
class Curl;

struct NestDevice : Device
{
	// mValue will be 'target'
	float mCurrent;
};

class NestSource : public Source
{
public:
  NestSource(const ConfigFile& config, Curl& curl);

  virtual void Populate(std::vector<Device*>& devices) override;
  virtual void GetState(const Device& device, UIState& uiState) override;
  virtual void EnabledClicked(Device& device, UIState& uiState) override;
  virtual void ValueChanged(Device& device, UIState& uiState) override;
  virtual void UpdateState(const Device& srcDevice, Device& dstDevice) override;

private:
	void SetTarget(const char* deviceID, float target);

private:
	std::string mClientID;
	std::string mClientSecret;
	std::string mRefreshToken;
	std::string mBearerToken; // TODO: this will periocially expire
};
