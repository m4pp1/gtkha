#pragma once
#include "Device/Derived/Sources/Source.h"
#include "Device/Derived/Sources/BasicDeviceUI.h"

struct ConfigFileSection;
class  ScriptReader;

class ScriptDeviceUI : public BasicDeviceUI
{
public:
	ScriptDeviceUI(Device* device, UIFactory* uiFactory) : BasicDeviceUI(device, uiFactory) {}
	virtual void CopyDeviceStateToUIControls() const override;
	virtual void UIControlStateChangedUpdateDevice(UIControl* control, DeviceMessage& message) override;
};

struct ScriptDevice : BasicDevice
{
	ScriptDevice(DeviceFactory* owner) : BasicDevice(owner) {}

	BoolPropertyData mHasValue = BoolPropertyData(true);

	virtual THash GetType() const override { return 'DSCR'; }
	virtual void Reflect(Reflectable::Data& data) const override
	{
		BasicDevice::Reflect(data);
		_Add(data, "hasValue", &mHasValue, PropertyDef::Flag_Script);
	}
};

class ScriptSource : public Source
{
public:
	// helper to handle wrap construction and Load() call, which needs to call virtuals
	template<typename T = ScriptSource>
	static T* Create(const SecretsReader& secretsConfig, const ConfigFileSection& scriptConfig)
	{
		T* scriptSource = new T(secretsConfig);
		scriptSource->Load(scriptConfig);
		return scriptSource;
	}

	ScriptSource(const SecretsReader& secretsConfig);

	virtual Device* CreateDevice() override { return new ScriptDevice(this); }
	virtual DeviceUI* CreateDeviceUI(Device* device, UIFactory* uiFactory) override { return new ScriptDeviceUI(device, uiFactory); }

	virtual const char* GetName() const override { return mAlias.c_str(); }
	virtual void Worker_Populate(DeviceMessageWorkerData& workerData, std::vector<Device*>& devices) override;

protected:
	void Load(const ConfigFileSection& scriptConfig);
	virtual ScriptReader* CreateScriptReader(const char* cmd);

	virtual bool Worker_HandleDeviceMessage(DeviceMessage& deviceMessage, DeviceMessageWorkerData& deviceWorkerData, float& outRequeueDelay) override;
	virtual std::string Worker_Describe() const override { return Source::Worker_Describe() + std::string(":") + mScript; }

private:
	std::string mScript;
	std::string mSuffix;
	std::string mAlias;

	// likely we could move a lot of this data and logic into a helper class
	// would allow Reader to support similar data
	Reflectable::Data mDeviceReflectData;
	static constexpr int def_not_found = -1;
	static constexpr int def_id = -2;
	std::vector<int> mDeviceToScriptIndex;
	std::vector<int> mScriptToDeviceIndex;
	int mIDScriptIndex;
};

class ScriptReader
{
public:	
	ScriptReader() {}
	virtual ~ScriptReader() {}

	virtual bool ReadLine(std::string& output) = 0;
};
