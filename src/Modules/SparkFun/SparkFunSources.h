#pragma once
#include "common.h"
#include "Device/Derived/Sources/Script/Script.h"
#include "Loader/Layout/Node/UI/UILayoutNode.h"
#include "Util/Config/ConfigFile.h"

class SparkFunModule;

#if 0
// Reflectable format for ScriptSource to populate
// - clumsy uber-struct containing super-set of properties needed for all types
// - properties here are for not for the instance (eg. no 'clicked')
//   but what we want to match against the script output
// - any reflected properties with PropertyDef::Flag_Script 
//   will be remapped by ScriptSource
#endif
struct SparkFunScriptDevice : public Device
{
	SparkFunScriptDevice(DeviceFactory* owner) : Device(owner) {}

	// ideally this would be in a member
	int GetSparkFunID() const
	{
		return atoi(mIniID.c_str());
	}

	#if 0
	BoolPropertyData        mFlag;
	FloatPropertyData       mValue;
	FloatPropertyData       mBri;
	FixedStringPropertyData mText;
	FixedStringPropertyData mEvents;

	virtual THash GetType() const override { return 'Dsfb'; }
	virtual void Reflect(Reflectable::Data& data) const override
	{
		Device::Reflect(data);
		_Add(data, "flag",   &mFlag,   PropertyDef::Flag_Script); 
		_Add(data, "value",  &mValue,  PropertyDef::Flag_Script); 
		_Add(data, "bri",    &mBri,    PropertyDef::Flag_Script); 
		_Add(data, "text",   &mText,   PropertyDef::Flag_Script); 
		_Add(data, "events", &mEvents, PropertyDef::Flag_Script);
	}
	#endif

	std::string mInitCmd;
};

// ScriptSource will do everything we need, we just need to customize its CreateDevice()
class SparkFunScriptSource : public ScriptSource
{
public:
	// nothing happens here, but ScriptSource::Load() will use scriptConfig
	SparkFunScriptSource(const SecretsReader& secretsConfig)
		: ScriptSource(secretsConfig)
	{
	}

	void SetModule(SparkFunModule* sfModule) { mModule = sfModule; }

	// vars loading mechanism: initiated through ini
	virtual void InitDeviceFromINI(SparkFunScriptDevice* device, const ConfigFileSection& section);

	// refresh mechanism: since Module implements Refreshable, it can relay stuff to us, per SparkFunModule::UpdateDevice
	virtual void RefreshDevice(SparkFunScriptDevice* device) {}

	// Source
	//virtual Device* CreateDevice() override { return new SparkFunScriptDevice(this); }
	virtual void Worker_Populate(DeviceMessageWorkerData& workerData, std::vector<Device*>& devices) override;

protected:
	// this part of ScriptSource is currently tied to BasicDevice
	// - it is instigated by a UILayoutNode sending a DeviceMessage
	// - when called, it will call: <script> <set> <data from DeviceMessage>
	//   probably instead it should have just looked up reflection data for deviceMessage.mChangedProperty,
	//   converted it to a string and catenated it to the end (ie. basically what it does now, but the condition changes
	//   from a property comparison to a property type check)
	virtual bool Worker_HandleDeviceMessage(DeviceMessage& deviceMessage, DeviceMessageWorkerData& deviceWorkerData, float& outRequeueDelay) override
	{
		// since we don't have ui, this won't be called
		// but tbh we probably should reuse the code - to call the script - once it's less BasicDevice specific
		assert(false);
		return true;
	}

	virtual ScriptReader* CreateScriptReader(const char* cmd) override;

protected:
	SparkFunModule* mModule = nullptr;
};

#if 0
// - UILayoutNode will automatically be created when we see its node name in a yaml file
//   which we catch via SparkFunModule::CreateUINode()
// - we define all the per-instance payload here
class SparkFunUILayoutNode : public UILayoutNode
{
public:
	virtual THash GetType() const override { return 'Lsfb'; }
	virtual void Reflect(Reflectable::Data& data) const override
	{
		_Add(data, "clickCmd", &mClickCmd);
		_Add(data, "twistCmd", &mTwistCmd);
	}

	struct SparkFunLayoutNodeInitData : LayoutNodeInitData
	{
		SparkFunLayoutNodeInitData(const LayoutNodeInitData& baseInit, const std::string& sourceName)
			: LayoutNodeInitData(baseInit)
			, mSourceName(sourceName)
		{
		}

		std::string mSourceName;
	};

	SparkFunUILayoutNode();
	~SparkFunUILayoutNode();

	virtual bool Load(const HNode* hNode, const LayoutNodeInitData& init) override;

	// utility function so we can reuse code externally with new modules.ini config
	// yet maintain the old yaml functionality
	static void Static_ParseEvents(const char* nodeName, SparkFunScriptDevice* buttonScriptDevice, const char* clickCmd, const char* twistCmd);

protected:
	// InternalCreateControls() should create nothing: we don't have any controls
	// ManuallyCopyNonPropertyDataToUIControls(): nothing
	// UIEvent(): since we have no controls, we can't be called back

	// process SparkFunScriptDevice::mEvents here, and send out mClickCmd
	virtual void RefreshComplete(Device* sourceDevice, bool applyResults) override;

private:
	FixedStringPropertyData mClickCmd;
	FixedStringPropertyData mTwistCmd;
	Device* mDevice;
};
#endif
