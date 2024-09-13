#pragma once
#include "Device/Basic/Sources/Source.h"
#include "Device/Basic/BasicDeviceUI.h"

struct ConfigFileSection;

class ScriptDeviceUI : public BasicDeviceUI
{
public:
	ScriptDeviceUI(Device* device) : BasicDeviceUI(device) {}
	virtual void GetUIState(UIState& uiState) const override;
	virtual void UIStateChanged(UIControl* control, UIState& uiState, DeviceMessage& message) override;
};

struct ScriptDevice : BasicDevice
{
	ScriptDevice(DeviceFactory* owner) : BasicDevice(owner) {}

	BoolPropertyData mHasValue = BoolPropertyData(true);

    virtual THash GetType() const override { return 'DSCR'; }
    virtual void Reflect(PropReflectData& data) const override
    {
		BasicDevice::Reflect(data);
        data.Add(PropertyDef("hasValue", PropertyType::Bool, offsetof(ScriptDevice, mHasValue), sizeof(mHasValue), PropertyDef::Flag_Script));
    }
};

class ScriptSource : public Source
{
public:
	ScriptSource(const SecretsReader& secretsConfig, const ConfigFileSection& scriptConfig);

	virtual Device* CreateDevice() override { return new ScriptDevice(this); }
	virtual DeviceUI* CreateDeviceUI(Device* device) override { return new ScriptDeviceUI(device); }

	virtual const char* GetName() const override { return mAlias.c_str(); }
	virtual void Worker_Populate(DeviceMessageWorkerData& workerData, std::vector<Device*>& devices) override;

protected:
	virtual bool Worker_HandleDeviceMessage(DeviceMessage& deviceMessage, DeviceMessageWorkerData& deviceWorkerData, float& outRequeueDelay) override;
	virtual std::string Worker_Describe() const override { return Source::Worker_Describe() + std::string(":") + mScript; }

private:
	std::string mScript;
	std::string mAlias;

	// likely we could move a lot of this data and logic into a helper class
	// would allow Reader to support similar data
	PropReflectData mDeviceReflectData;
	static constexpr int def_not_found = -1;
	static constexpr int def_id = -2;
	std::vector<int> mDeviceToScriptIndex;
	std::vector<int> mScriptToDeviceIndex;
	int mIDScriptIndex;
};
