#pragma once
#include "Device/Basic/Sources/Source.h"
#include "Device/Basic/BasicDeviceUI.h"

typedef struct _snd_mixer_elem snd_mixer_elem_t;

class AlsaDeviceUI : public BasicDeviceUI
{
public:
	AlsaDeviceUI(Device* device) : BasicDeviceUI(device) {}
	virtual void GetUIState(UIState& uiState) const override;
	virtual void UIStateChanged(UIControl* control, UIState& uiState, DeviceMessage& message) override;
};

struct AlsaDevice : BasicDevice
{
	AlsaDevice(DeviceFactory* owner) : BasicDevice(owner) {}

	enum class EType
	{
		Playback,
		Capture,
		
		None
	};

	FloatPropertyData       mMin = FloatPropertyData(0.0f);
	FloatPropertyData       mMax = FloatPropertyData(0.0f); // odd default, but tbh it should always be initialized
	FixedStringPropertyData mCardID;
	FixedStringPropertyData mElemName;
	IntPropertyData         mType = IntPropertyData((int)EType::None);

    virtual THash GetType() const override { return 'DALS'; }
    virtual void Reflect(PropReflectData& data) const override
    {
		BasicDevice::Reflect(data);
        data.Add(PropertyDef("min",      PropertyType::Float,       offsetof(AlsaDevice, mMin),          sizeof(mMin)      ));
        data.Add(PropertyDef("max",      PropertyType::Float,       offsetof(AlsaDevice, mMax),          sizeof(mMax)      ));
        data.Add(PropertyDef("cardID",   PropertyType::FixedString, offsetof(AlsaDevice, mCardID),       sizeof(mCardID)   ));
        data.Add(PropertyDef("elemName", PropertyType::FixedString, offsetof(AlsaDevice, mElemName),     sizeof(mElemName) ));
        data.Add(PropertyDef("type",     PropertyType::Int,         offsetof(AlsaDevice, mType),         sizeof(mType)     ));
    }
};

class AlsaSource : public Source
{
public:
	AlsaSource(const SecretsReader& secretsConfig);
	virtual ~AlsaSource();

	virtual Device* CreateDevice() override { return new AlsaDevice(this); }
	virtual DeviceUI* CreateDeviceUI(Device* device) override { return new AlsaDeviceUI(device); }
	virtual void Worker_Populate(DeviceMessageWorkerData& workerData, std::vector<Device*>& devices) override;

protected:
	virtual bool Worker_HandleDeviceMessage(DeviceMessage& deviceMessage, DeviceMessageWorkerData& deviceWorkerData, float& outRequeueDelay) override;

private:
	void Worker_PopulateCard(const char* cardID, int& uid, std::vector<Device*>& devices);
	void Worker_AddDevice(
		const char* cardID, const char* name, const char* sname, snd_mixer_elem_t* elem,
		AlsaDevice::EType type,
		int& uid, std::vector<Device*>& devices);

	float UnitToVolume(const float unit,   float min, float max) const { float range = max - min; return (unit * range) + min;   }
	float VolumeToUnit(const float volume, float min, float max) const { float range = max - min; return (volume - min) / range; }
};
