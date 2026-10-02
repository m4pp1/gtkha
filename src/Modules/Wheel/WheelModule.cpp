/*
 * i can't think of a better name than wheel right now ;P
 *
 * something which 
 * - we can select which input we want to change
 *   (eg. by clicking the wheel to cycle, or by pressing buttons to set the selection)
 * - we can then use a wheel to set the value of that input
 * 
 * this is tolerably generic in that it can control a source/device pair
 */
#include "Modules/Wheel/WheelModule.h"
#include "Device/Base/DeviceFactory.h"
#include "Device/Basic/BasicDevice.h"
#include "Device/Message/DeviceMessage.h"
#include "Device/SourceMain.h"
#include "Refresh/Refresh.h"
#include "Util/Config/ConfigFile.h"
#include "Util/Config/HNode.h"
#include "Util/Exec.h"
#include "Util/Log.h"

REGISTER_MODULE_FACTORY(Wheel, WheelModule, WheelModule);

class MeterRefreshable : public Refreshable
{
public:
	MeterRefreshable(WheelModule::MeterDef& def)
		: mDef(def)
	{
	}

	// Refreshable
	virtual std::string Worker_DescribeRefreshable() const override
	{
		// in an ideal world, WheelModule ctor would have been able to get the config file and line we were created from
		// as we managed to do in UILayoutNode::Worker_DescribeRefreshable(), but that information was lost by that point
		return std::string("WheelModule-") + mDef.mLabel;
	}
	virtual void RefreshStarted() override
	{
		mValid = false;
	}
	virtual void RefreshComplete(Device* sourceDevice, bool applyResults) override
	{
		const bool debug = false;

		// lazy assumption, ideally we'd use reflection to look up the property name instead
		BasicDevice* srcBasicDevice = (BasicDevice*)sourceDevice;
		BasicDevice* dstBasicDevice = mDef.mTargetDevice;

		if (sourceDevice && applyResults)
		{
			dstBasicDevice->RefreshFrom(*srcBasicDevice);
			//mValue = basicDevice->mValue.Get();
			mValid = true;

			if (debug)
				printf("%s: %.02f\n", dstBasicDevice->mIniID.c_str(), dstBasicDevice->mValue.Get());
		}
		else if (debug)
			printf("%s: INVALID\n", dstBasicDevice->mIniID.c_str());
	}

private:
	WheelModule::MeterDef& mDef;
	//FloatPropertyData mValue;
	bool mValid = false;
};

WheelModule::WheelModule(const InitParams& initParams)
	: Module(initParams)
{
	// fka void SparkFunModule::LoadMeterDefs()
	for(const ConfigFileKeyValue& keyValue : initParams.mModuleConfig.m_keys)
	{
		const char* key = keyValue.m_key.c_str();

		char* slash = const_cast<char*>(strchr(key, '/'));
		assertm(slash, "%s: wheel definition needs slash delimited source/device pair", key);
		*slash++ = 0;


		MeterDef def;
		def.mLabel = keyValue.m_value;
		def.mSourceName = key;
		def.mDeviceName = slash;
		mMeters.push_back(def);
	}

	Exec::RegisterBang("wheel_scroll", Bang_TwistScroll);
	Exec::RegisterBang("wheel_click", Bang_TwistClick);
	Exec::RegisterBang("wheel_set", Bang_SetMeterN);
}

// fka void SparkFunModule::AddMeterRefreshables()
void WheelModule::InitMainWindow(const InitMainWindowState& initMainWindowState)
{
	for(MeterDef& def : mMeters)
	{
		// create target refreshable
		def.mRefreshable = new MeterRefreshable(def);

		// create an HNode with sufficient data for Source::CreateDeviceFromHNode()
		HNode hNode;
		hNode.AddKeyValue("id", def.mDeviceName.c_str());
		hNode.AddKeyValue("label", def.mLabel.c_str());
		#if 0 // fails because it isn't at the frequency of the source
		char freq[64];
		sprintf(freq, "%.02f", SparkFun_UpdateFrequency);
		hNode.AddKeyValue("frequency", freq);
		#endif

		// look up the source by name, ask it to create us a compatible Device which will be our holder.
		// during populate it will call the Refreshable's RefreshComplete, where we can populate data
		def.mTargetDevice = (BasicDevice*)CreateRefreshableDevice(def.mRefreshable, def.mSourceName, &hNode, RefreshHandler::Static_Get());
	}
}

void WheelModule::DestroyMainWindow()
{
	// fka void SparkFunModule::RemoveMeterSources()
	for(MeterDef& def : mMeters)
	{
		RefreshHandler::Static_Get().RemoveDeviceRefreshable(def.mRefreshable);
	}
}

std::string WheelModule::GetText(const size_t lcdWidth) const
{
	std::string twist;

	if (mSelectedMeter >= 0 && mSelectedMeter < mMeters.size())
	{
		twist = mMeters[mSelectedMeter].Format(lcdWidth);
		//twist.resize(40);
	}

	return twist;
}

std::string WheelModule::MeterDef::Format(const size_t lcdWidth) const
{
	char lhs[256];
	sprintf(lhs, "%s:", mTargetDevice->mName.Get());

	char rhs[32];
	sprintf(rhs, "%.02f", mTargetDevice->mValue.Get());

	while(strlen(lhs) + strlen(rhs) < lcdWidth)
		strcat(lhs, " ");
	strcat(lhs, rhs);
	return std::string(lhs);
}

int WheelModule::Bang_TwistScroll(const char* args, Exec::TStringArray* outStrings)
{
	ModuleRegistry::Static_FindRef<WheelModule>().MeterScroll(args);
	return 0;
}

void WheelModule::MeterScroll(const char* args)
{
	//printf("args:%s\n", args);

	if (mSelectedMeter >= 0 && mSelectedMeter < mMeters.size())
	{
		MeterDef& meter = mMeters[mSelectedMeter];
		BasicDevice* basicDevice = (BasicDevice*)meter.mTargetDevice;

		float old = basicDevice->mValue.Get();
		float f = old;
		float delta = atof(args);
		// TODO: values from correct step/min/max (eg. DeviceFactory::UI_GetSliderRanges())
		delta *= 0.1f;
		f += delta;
		f = std::min(f, 1.0f);
		f = std::max(f, 0.0f);
		basicDevice->mValue.Set(f);

		// see DeviceLayoutNode::ProcessEvent(UIControl* control)
		// better still: BasicDeviceUILayoutNode::UIEvent()
		DeviceFactory* handler = basicDevice->mOwner;
		DeviceMessage* message = new DeviceMessage(handler);
		message->mDevice = basicDevice;
		message->mChangedProperty = &basicDevice->mValue;
		// give ui a chance to modify it
		handler->UI_ChangedDeviceProperty(*message->mDevice, *message);
		// if it's still valid
		if (message->mChangedProperty != DeviceMessage::PropNone)
			handler->QueueWorkerMessage(message);
		else
			delete message;

		//printf("changing %s from %.02f to %.02f\n", basicDevice->mIniID.c_str(), old, f);
	}
}

int WheelModule::Bang_TwistClick(const char* args, Exec::TStringArray* outStrings)
{
	ModuleRegistry::Static_FindRef<WheelModule>().MeterClick();

	return 0;
}

void WheelModule::MeterClick()
{
	if (++mSelectedMeter >= mMeters.size())
		mSelectedMeter = 0;
}

int WheelModule::Bang_SetMeterN(const char* args, Exec::TStringArray* outStrings)
{
	int n = atoi(args);
	ModuleRegistry::Static_FindRef<WheelModule>().MeterSetN(n);

	return 0;
}

void WheelModule::MeterSetN(int index)
{
	if (index >= 0 && index < mMeters.size())
		mSelectedMeter = index;
	else
		warn("WheelModule::MeterSetN(%d): index outside mMeters[]", index);
}
