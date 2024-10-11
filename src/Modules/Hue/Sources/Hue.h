#pragma once
#include "Device/Derived/Basic/Sources/Source.h"
#include "Device/Derived/Basic/BasicDeviceUI.h"
#include "Util/Curl.h"

class HueDeviceUI : public BasicDeviceUI
{
public:
	HueDeviceUI(Device* device, UIFactory* uiFactory) : BasicDeviceUI(device, uiFactory) {}

	virtual void CopyDeviceStateToUIControls() const override;
	virtual void UIControlStateChangedUpdateDevice(UIControl* control, DeviceMessage& message) override;

private:
	void UpdateSliderEnabled() const;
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
	virtual void Reflect(Reflectable::Data& data) const override
	{
		BasicDevice::Reflect(data);
		_Add(data, "type",   &mType         );
		_Add(data, "hasBri", &mHasBrightness);
	}
};

class HueSource : public Source
{
public:
	HueSource(const SecretsReader& secretsConfig);

	virtual Device* CreateDevice() override { return new HueDevice(this); }
	virtual DeviceUI* CreateDeviceUI(Device* device, UIFactory* uiFactory) override { return new HueDeviceUI(device, uiFactory); }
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
