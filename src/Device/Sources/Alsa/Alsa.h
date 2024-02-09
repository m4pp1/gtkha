#pragma once
#include "Device/Sources/Source.h"
#include "Device/BasicDevice.h"

typedef struct _snd_mixer_elem snd_mixer_elem_t;

struct AlsaDevice : BasicDevice
{
	AlsaDevice(DeviceFactory* owner, const TDevicePropertyDefArray& defs) : BasicDevice(owner, defs) {}
	virtual void GetUIState(UIState& uiState) const override;
	virtual void UIStateChanged(int propID, UIState& uiState, DeviceMessage& message) override;
};

class AlsaSource : public Source
{
public:
	static constexpr int Prop_Min      = BasicDevice::Prop_Num + 0;
	static constexpr int Prop_Max      = BasicDevice::Prop_Num + 1;
	static constexpr int Prop_CardID   = BasicDevice::Prop_Num + 2;
	static constexpr int Prop_ElemName = BasicDevice::Prop_Num + 3;
	static constexpr int Prop_Type     = BasicDevice::Prop_Num + 4;
	static constexpr int Prop_Num      = BasicDevice::Prop_Num + 5;

	enum class EType
	{
		Playback,
		Capture,
	};

	AlsaSource(const ConfigFile& config);

	virtual Device* CreateDevice() override { return new AlsaDevice(this, mDefs); }
	virtual void Worker_Populate(WorkerData& workerData, std::vector<Device*>& devices) override;

protected:
	virtual bool Worker_HandleMessage(std::shared_ptr<Message> message, WorkerData& workerData) override;

private:
	void Worker_PopulateCard(const char* cardID, int& uid, std::vector<Device*>& devices);
	void Worker_AddDevice(
		const char* cardID, const char* name, const char* sname, snd_mixer_elem_t* elem,
		EType type,
		int& uid, std::vector<Device*>& devices);

	float UnitToVolume(const float unit,   float min, float max) const { float range = max - min; return (unit * range) + min;   }
	float VolumeToUnit(const float volume, float min, float max) const { float range = max - min; return (volume - min) / range; }
};
