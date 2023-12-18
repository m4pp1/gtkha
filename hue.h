#pragma once
#include "source.h"
#include "curl.h"

struct HueDevice : public Device
{
  enum class Type
  {
    // use 'light' api
    Light,
    // use 'groups' api
    Group,
    Room,

    Num
  };

  Type mType;
};

class HueSource : public Source
{
public:
  HueSource(const ConfigFile& config, Curl& curl);

  virtual void Populate(std::vector<Device*>& devices) override;
  virtual void GetState(const Device& device, UIState& uiState) override;
  virtual void EnabledClicked(Device& device, UIState& uiState) override;
  virtual void ValueChanged(Device& device, UIState& uiState) override;

private:
  void PopulateGroups(std::vector<Device*>& devices);
  void PopulateLights(std::vector<Device*>& devices);
  void SetGroupEnabled(int groupID, bool enabled);
  void SetLightEnabled(int lightID, bool enabled);
  void SetLightValue(int lightID, float brightness);

private:
  std::string mHub;
  std::string mKey;
  Curl::Headers mHeaders;
};
