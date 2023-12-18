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
  virtual void Cmd_SetEnabled(const Device& device, bool enabled) override;
  virtual void Cmd_SetValue(const Device& device, float value) override;

  virtual void UI_GetState(const Device& device, UIState& uiState) override;
  virtual void UI_ClickEnabled(const Device& device, UIState& uiState) override;
  virtual void UI_SetValue(const Device& device, UIState& uiState) override;

private:
	void SetTarget(const char* deviceID, float target);

private:
	std::string mClientID;
	std::string mClientSecret;
	std::string mRefreshToken;
	std::string mBearerToken; // TODO: this will periocially expire
};
