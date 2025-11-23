#pragma once
#include "common.h"
#include "Modules/Module.h"
#include "Util/Exec.h" // Exec::TStringArray

class Refreshable;
struct BasicDevice;

class WheelModule : public Module
{
public:
	WheelModule(const InitParams& initParams);

	virtual void InitMainWindow(const InitMainWindowState& initMainWindowState) override;
	virtual void DestroyMainWindow() override;

	std::string GetText(const size_t lcdWidth) const;

private:
	static int Bang_TwistScroll(const char* args, Exec::TStringArray* outStrings);
	static int Bang_TwistClick(const char* args, Exec::TStringArray* outStrings);
	static int Bang_SetMeterN(const char* args, Exec::TStringArray* outStrings);

	void MeterScroll(const char* args);
	void MeterClick();
	void MeterSetN(int index);

private:
	friend class MeterRefreshable;
	struct MeterDef
	{
		// public
		std::string mLabel;
		std::string mSourceName;
		std::string mDeviceName;
		std::string mPropertyName = "value"; // BasicDevice::mValue

		std::string Format(const size_t lcdWidth) const;

		// private
		Refreshable* mRefreshable;
		BasicDevice* mTargetDevice;
	};
	std::vector<MeterDef> mMeters;
	int mSelectedMeter = 0;
};
