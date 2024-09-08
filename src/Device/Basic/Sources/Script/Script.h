#pragma once
#include "Device/Basic/Sources/Source.h"
#include "Device/Basic/BasicDeviceUI.h"

struct ConfigFileSection;
class  Curl;
/*
class ScriptDeviceUI : public BasicDeviceUI
{
public:
	ScriptDeviceUI(Device* device) : BasicDeviceUI(device) {}
	virtual void GetUIState(UIState& uiState) const override;
	virtual void UIStateChanged(int controlID, UIState& uiState, DeviceMessage& message) override;
};

class ScriptSource : public Source
{
public:
	static constexpr int Prop_HasValue= BasicProp_Num + 0;
	static constexpr int Prop_Num     = BasicProp_Num + 1;

	ScriptSource(const SecretsReader& secretsConfig, const ConfigFileSection& scriptConfig);

	virtual const char* GetName() const override { return mAlias.c_str(); }
	virtual DeviceUI* CreateDeviceUI(Device* device) override { return new ScriptDeviceUI(device); }
	virtual void Worker_Populate(DeviceMessageWorkerData& workerData, std::vector<Device*>& devices) override;

protected:
	virtual bool Worker_HandleDeviceMessage(DeviceMessage& deviceMessage, DeviceMessageWorkerData& deviceWorkerData, float& outRequeueDelay) override;
	virtual std::string Worker_Describe() const override { return Source::Worker_Describe() + std::string(":") + mScript; }

private:
	std::string mScript;
	std::string mAlias;
	int mIDIndex = -1;
	int mNameIndex = -1;
	int mEnabledIndex = -1;
	int mValueIndex = -1;
};
*/