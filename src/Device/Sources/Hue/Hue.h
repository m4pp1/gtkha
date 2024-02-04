#pragma once
#include "Device/Sources/Source.h"
#include "Device/BasicDevice.h"
#include "util/curl.h"

struct HueDevice : BasicDevice
{
	enum class Type
	{
		// use 'light' api
		Light,
		// use 'groups' api
		Group,
		Room,

		Num
	};

	Type mType;
	bool mHasBrightness;

	virtual void RefreshFrom(const Device& srcDevice) override
	{
		Device::RefreshFrom(srcDevice);
		const HueDevice& hueDevice = (const HueDevice&)srcDevice;

		mType = hueDevice.mType;
		mHasBrightness = hueDevice.mHasBrightness;
	}

	virtual void GetUIState(UIState& uiState) const override;
	virtual void EnabledClicked(int propID, UIState& uiState, DeviceMessage& message) override;
	virtual void ValueChanged(int propID, UIState& uiState, DeviceMessage& message) override;
};

class HueSource : public Source
{
public:
	HueSource(const ConfigFile& config);

	virtual Device* CreateDevice() override { return new HueDevice; }
	virtual void Worker_Populate(WorkerData& workerData, std::vector<Device*>& devices) override;

	/*enum class EventType
	{
		SetGroupEnabled,
		SetLightEnabled,
		SetLightValue,
	};*/

protected:
	void Worker_PopulateGroups(WorkerData& workerData, std::vector<Device*>& devices);
	void Worker_PopulateLights(WorkerData& workerData, std::vector<Device*>& devices);
	
	virtual bool Worker_HandleMessage(std::shared_ptr<Message> message, WorkerData& workerData) override;
	void Worker_SetGroupEnabled(WorkerData& workerData, int groupID, bool enabled);
	void Worker_SetLightEnabled(WorkerData& workerData, int lightID, bool enabled);
	void Worker_SetLightValue(WorkerData& workerData, int lightID, float brightness);


private:
	std::string mHub;
	std::string mKey;
	Curl::Headers mHeaders;
};
