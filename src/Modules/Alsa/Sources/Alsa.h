#pragma once
#include "Device/Basic/Sources/Source.h"
#include "Device/Basic/BasicDeviceUI.h"
/*
typedef struct _snd_mixer_elem snd_mixer_elem_t;

class AlsaDeviceUI : public BasicDeviceUI
{
public:
	AlsaDeviceUI(Device* device) : BasicDeviceUI(device) {}
	virtual void GetUIState(UIState& uiState) const override;
	virtual void UIStateChanged(int controlID, UIState& uiState, DeviceMessage& message) override;
};

class AlsaSource : public Source
{
public:
	static constexpr int Prop_Min      = BasicProp_Num + 0;
	static constexpr int Prop_Max      = BasicProp_Num + 1;
	static constexpr int Prop_CardID   = BasicProp_Num + 2;
	static constexpr int Prop_ElemName = BasicProp_Num + 3;
	static constexpr int Prop_Type     = BasicProp_Num + 4;
	static constexpr int Prop_Num      = BasicProp_Num + 5;

	enum class EType
	{
		Playback,
		Capture,
		
		None
	};

	AlsaSource(const SecretsReader& secretsConfig);
	virtual ~AlsaSource();

	virtual DeviceUI* CreateDeviceUI(Device* device) override { return new AlsaDeviceUI(device); }
	virtual void Worker_Populate(DeviceMessageWorkerData& workerData, std::vector<Device*>& devices) override;

protected:
	virtual bool Worker_HandleDeviceMessage(DeviceMessage& deviceMessage, DeviceMessageWorkerData& deviceWorkerData, float& outRequeueDelay) override;

private:
	void Worker_PopulateCard(const char* cardID, int& uid, std::vector<Device*>& devices);
	void Worker_AddDevice(
		const char* cardID, const char* name, const char* sname, snd_mixer_elem_t* elem,
		EType type,
		int& uid, std::vector<Device*>& devices);

	float UnitToVolume(const float unit,   float min, float max) const { float range = max - min; return (unit * range) + min;   }
	float VolumeToUnit(const float volume, float min, float max) const { float range = max - min; return (volume - min) / range; }
};
*/