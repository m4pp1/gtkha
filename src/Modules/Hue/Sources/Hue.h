#pragma once
#include "Device/Basic/Sources/Source.h"
#include "Device/Basic/BasicDeviceUI.h"
#include "Util/Curl.h"

class HueDeviceUI : public BasicDeviceUI
{
public:
	HueDeviceUI(Device* device) : BasicDeviceUI(device) {}

	virtual void GetUIState(UIState& uiState) const override;
	virtual void UIStateChanged(int controlID, UIState& uiState, DeviceMessage& message) override;

private:
	void UpdateSliderEnabled(UIState& uiState) const;
};

class HueSource : public Source
{
public:
	static constexpr int Prop_Type          = BasicProp_Num + 0;
	static constexpr int Prop_HasBrightness = BasicProp_Num + 1;
	static constexpr int Prop_Num           = BasicProp_Num + 2;

	enum class EType
	{
		// use 'light' api
		Light,
		// use 'groups' api
		Group,
		Room,

		Num
	};

	HueSource(const SecretsReader& secretsConfig);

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
