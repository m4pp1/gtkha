#pragma once
#include "Device/Basic/Sources/Source.h"
#include "Device/Basic/BasicDeviceUI.h"
#include "Util/Curl.h"

class HueDeviceUI : public BasicDeviceUI
{
public:
	HueDeviceUI(Device* device) : BasicDeviceUI(device) {}

	virtual void GetUIState(UIState& uiState) const override;
	virtual void UIStateChanged(UIControl* control, UIState& uiState, DeviceMessage& message) override;

private:
	void UpdateSliderEnabled(UIState& uiState) const;
};

struct HueDevice : BasicDevice
{
	HueDevice(DeviceFactory* owner) : BasicDevice(owner) {}

	enum class EType
	{
		// use 'light' api
		Light,
		// use 'groups' api
		Group,
		Room,

		Num
	};

	IntPropertyData  mType          = IntPropertyData((int)EType::Num);
	BoolPropertyData mHasBrightness = BoolPropertyData(true); // TODO: HACKed this to true, because nothing is monitoring the binding

    virtual THash GetType() const override { return 'DHUE'; }
    virtual void Reflect(PropReflectData& data) const override
    {
		BasicDevice::Reflect(data);
        data.Add(PropertyDef("type",   PropertyType::Int,  offsetof(HueDevice, mType),          sizeof(mType)));
        data.Add(PropertyDef("hasBri", PropertyType::Bool, offsetof(HueDevice, mHasBrightness), sizeof(mHasBrightness)));
    }
};

class HueSource : public Source
{
public:
	HueSource(const SecretsReader& secretsConfig);

	virtual Device* CreateDevice() override { return new HueDevice(this); } // TODO: how did it compile without this line?!
	virtual DeviceUI* CreateDeviceUI(Device* device) override { return new HueDeviceUI(device); }
	virtual void Worker_Populate(DeviceMessageWorkerData& workerData, std::vector<Device*>& devices) override;

protected:
	void Worker_PopulateGroups(DeviceMessageWorkerData& workerData, std::vector<Device*>& devices);
	void Worker_PopulateLights(DeviceMessageWorkerData& workerData, std::vector<Device*>& devices);
	
	virtual bool Worker_HandleDeviceMessage(DeviceMessage& deviceMessage, DeviceMessageWorkerData& deviceWorkerData, float& outRequeueDelay) override;
	void Worker_SetGroupEnabled(DeviceMessageWorkerData& workerData, int groupID, bool enabled);
	void Worker_SetLightEnabled(DeviceMessageWorkerData& workerData, int lightID, bool enabled);
	void Worker_SetLightValue(DeviceMessageWorkerData& workerData, int lightID, float brightness);

private:
	std::string mHub;
	std::string mKey;
	Curl::Headers mHeaders;
};
