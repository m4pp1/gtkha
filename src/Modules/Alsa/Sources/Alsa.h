#pragma once
#include "Device/Derived/Basic/Sources/Source.h"
#include "Device/Derived/Basic/BasicDeviceUI.h"

typedef struct _snd_mixer_elem snd_mixer_elem_t;

class AlsaDeviceUI : public BasicDeviceUI
{
public:
	AlsaDeviceUI(Device* device, UIFactory* uiFactory) : BasicDeviceUI(device, uiFactory) {}
	virtual void CopyDeviceStateToUIControls() const override;
	virtual void UIControlStateChangedUpdateDevice(UIControl* control, DeviceMessage& message) override;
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
	virtual void Reflect(Reflectable::Data& data) const override
	{
		BasicDevice::Reflect(data);
		_Add(data, "min",      &mMin     );
		_Add(data, "max",      &mMax     );
		_Add(data, "cardID",   &mCardID  );
		_Add(data, "elemName", &mElemName);
		_Add(data, "type",     &mType    );
	}
};

class AlsaSource : public Source
{
public:
	AlsaSource(const SecretsReader& secretsConfig);
	virtual ~AlsaSource();

	virtual Device* CreateDevice() override { return new AlsaDevice(this); }
	virtual DeviceUI* CreateDeviceUI(Device* device, UIFactory* uiFactory) override { return new AlsaDeviceUI(device, uiFactory); }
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
