#pragma once
#include "sources/source.h"
#include "util/curl.h"

struct HueDevice : Device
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

  virtual void RefreshFrom(const Device& srcDevice) override
  {
    Device::RefreshFrom(srcDevice);

    mType = ((HueDevice&)srcDevice).mType;
  }

  virtual void GetUIState(UIState& uiState) const override;
  virtual void EnabledClicked(UIState& uiState) override;
  virtual void ValueChanged(UIState& uiState) override;
};

class HueSource : public Source
{
public:
  HueSource(const ConfigFile& config, Curl& curl, JsonBuf& jsonBuf);

  virtual Device* CreateDevice() override { return new HueDevice; }
  virtual void Populate(WorkerData& workerData, std::vector<Device*>& devices) override;
  virtual Page GetPage() const override { return Page::Light; }

  enum class EventType
  {
    SetGroupEnabled,
    SetLightEnabled,
    SetLightValue,
  };

protected:
  friend HueDevice;
  void PopulateGroups(WorkerData& workerData, std::vector<Device*>& devices);
  void PopulateLights(WorkerData& workerData, std::vector<Device*>& devices);
  void SetGroupEnabled(WorkerData& workerData, int groupID, bool enabled);
  void SetLightEnabled(WorkerData& workerData, int lightID, bool enabled);
  void SetLightValue(WorkerData& workerData, int lightID, float brightness);

  virtual bool QueueCallback(SourceMessage& message, WorkerData& workerData) override;

private:
  std::string mHub;
  std::string mKey;
  Curl::Headers mHeaders;
};
