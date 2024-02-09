#pragma once
#include "Device/Sources/Source.h"
#include "Device/BasicDevice.h"
#include "Util/Curl.h"

struct HueDevice : BasicDevice
{
	static constexpr int Prop_Type          = (int)EPropID::Num + 0;
	static constexpr int Prop_HasBrightness = (int)EPropID::Num + 1;
	static constexpr int Prop_Num           = (int)EPropID::Num + 2;

	enum class EType
	{
		// use 'light' api
		Light,
		// use 'groups' api
		Group,
		Room,

		Num
	};

	HueDevice(DeviceFactory* owner, const TDevicePropertyDefArray& defs) : BasicDevice(owner, defs) {}

	virtual void GetUIState(UIState& uiState) const override;
	virtual void UIStateChanged(int propID, UIState& uiState, DeviceMessage& message) override;
};

class HueSource : public Source
{
public:
	HueSource(const ConfigFile& config);

	virtual Device* CreateDevice() override { return new HueDevice(this, mDefs); }
	virtual void Worker_Populate(WorkerData& workerData, std::vector<Device*>& devices) override;

protected:
	void Worker_PopulateGroups(WorkerData& workerData, std::vector<Device*>& devices);
	void Worker_PopulateLights(WorkerData& workerData, std::vector<Device*>& devices);
	
	virtual bool Worker_HandleMessage(std::shared_ptr<Message> message, WorkerData& workerData) override;
	void Worker_SetGroupEnabled(WorkerData& workerData, int groupID, bool enabled);
	void Worker_SetLightEnabled(WorkerData& workerData, int lightID, bool enabled);
	void Worker_SetLightValue(WorkerData& workerData, int lightID, float brightness);


private:
	TDevicePropertyDefArray mDefs;

	std::string mHub;
	std::string mKey;
	Curl::Headers mHeaders;
};
