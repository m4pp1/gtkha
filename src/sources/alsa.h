#pragma once
#include "sources/source.h"

typedef struct _snd_mixer_elem snd_mixer_elem_t;

struct AlsaDevice : Device
{
	float mMin, mMax;
	std::string mCardID;
	std::string mElemName;
  enum class Type
  {
    Playback,
    Capture,
  } mType;

  virtual void GetState(UIState& uiState) const override;
  virtual void EnabledClicked(UIState& uiState) override;
  virtual void ValueChanged(UIState& uiState) override;
};

class AlsaSource : public Source
{
public:
  AlsaSource(const ConfigFile& config, Curl& curl, JsonBuf& jsonBuf);

  virtual void Populate(JsonBuf& jsonBuf, std::vector<Device*>& devices) override;
  virtual Page GetPage() const override { return Page::Audio; }

  enum class EventType
  {
  	SetEnabled,
  	SetVolume,
  };

protected:
	friend AlsaDevice;
	virtual bool QueueCallback(SourceMessage& message, JsonBuf& jsonBuf) override;

private:
  void PopulateCard(const char* cardID, int& uid, std::vector<Device*>& devices);
  void AddDevice(
    const char* cardID, const char* name, const char* sname, snd_mixer_elem_t* elem,
    AlsaDevice::Type type,
    int& uid, std::vector<Device*>& devices);
};
