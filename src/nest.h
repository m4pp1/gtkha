#pragma once
#include "source.h"

class ConfigFile;
class Curl;

struct NestDevice : Device
{
	// mValue will be 'target'
	float mCurrent;

  virtual void GetState(UIState& uiState) const override;
  virtual void EnabledClicked(UIState& uiState) override;
  virtual void ValueChanged(UIState& uiState) override;
  virtual void UpdateStateFrom(const Device& srcDevice) override;
};

class NestSource : public Source
{
public:
  NestSource(const ConfigFile& config, Curl& curl);

  virtual void Populate(std::vector<Device*>& devices) override;

  enum class EventType
  {
  	SetTarget,
  };

protected:
	virtual bool QueueCallback(struct SourceMessage& message) override;

	friend NestDevice;
	bool SetTarget(const char* deviceID, float target);

private:
	std::string mClientID;
	std::string mClientSecret;
	std::string mRefreshToken;
	std::string mBearerToken; // TODO: this will periocially expire
};
