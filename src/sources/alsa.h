#pragma once
#include "sources/source.h"

typedef struct _snd_mixer_elem snd_mixer_elem_t;

struct AlsaDevice : Device
{
	float mMin, mMax, mRange;
	std::string mCardID;
	std::string mElemName;
  enum class Type
  {
    Playback,
    Capture,
  } mType;

  float UnitToVolume(const float unit) const   { return (unit * mRange) + mMin; }
  float VolumeToUnit(const float volume) const { return (volume - mMin) / mRange; }

  virtual void RefreshFrom(const Device& srcDevice) override
  {
    Device::RefreshFrom(srcDevice);

    const AlsaDevice& srcAlsaDevice = (const AlsaDevice&)srcDevice;
    mMin = srcAlsaDevice.mMin;
    mMax = srcAlsaDevice.mMax;
    mRange = srcAlsaDevice.mRange;
    mCardID = srcAlsaDevice.mCardID;
    mElemName = srcAlsaDevice.mElemName;
    mType = srcAlsaDevice.mType;
  }

  virtual void GetUIState(UIState& uiState) const override;
  virtual void EnabledClicked(UIState& uiState) override;
  virtual void ValueChanged(UIState& uiState) override;
};

class AlsaSource : public Source
{
public:
  AlsaSource(const ConfigFile& config, Curl& curl, JsonBuf& jsonBuf);

  virtual Device* CreateDevice() override { return new AlsaDevice; }
  virtual void Populate(WorkerData& workerData, std::vector<Device*>& devices) override;
  virtual Page GetPage() const override { return Page::Audio; }

  enum class EventType
  {
  	SetEnabled,
  	SetVolume,
  };

protected:
	friend AlsaDevice;
	virtual bool QueueCallback(SourceMessage& message, WorkerData& workerData) override;

private:
  void PopulateCard(const char* cardID, int& uid, std::vector<Device*>& devices);
  void AddDevice(
    const char* cardID, const char* name, const char* sname, snd_mixer_elem_t* elem,
    AlsaDevice::Type type,
    int& uid, std::vector<Device*>& devices);
};
