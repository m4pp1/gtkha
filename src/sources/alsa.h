#pragma once
#include "sources/source.h"

typedef struct _snd_mixer_elem snd_mixer_elem_t;

struct MixerDevice : Device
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

class MixerSource : public Source
{
public:
  MixerSource(const ConfigFile& config, Curl& curl, JsonBuf& jsonBuf);

  virtual void Populate(JsonBuf& jsonBuf, std::vector<Device*>& devices) override;

  enum class EventType
  {
  	SetEnabled,
  	SetVolume,
  };

protected:
	friend MixerDevice;
	virtual bool QueueCallback(SourceMessage& message, JsonBuf& jsonBuf) override;

private:
  void PopulateCard(const char* cardID, int& uid, std::vector<Device*>& devices);
  void AddDevice(
    const char* cardID, const char* sname, snd_mixer_elem_t* elem,
    MixerDevice::Type type,
    int& uid, std::vector<Device*>& devices);
};
