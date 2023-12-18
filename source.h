#pragma once
#include "common.h"

class Curl;
class ConfigFile;

// Device instance
struct Device
{
	// unique identifiers, both should be set for commands, Source decides which to use
	int mIDInt;         // generally for ui
	std::string mIDStr; // generally for sending commands

	std::string mName;  // human readable name

	class Source* mSource;

	// TODO: abstract into DeviceFields
	bool mEnabled;
	float mValue;
};

// Source of Devices
class Source
{
public:
	Source(const ConfigFile& config, Curl& curl) : mCurl(curl) {}

	// these are populated from the ini during ctor
	const std::vector<std::string>& GetEnabledNames() const { return mEnabledNames; }
	bool IsEnabled(const std::string& findName) const
	{
		for(const std::string& name : mEnabledNames)
			if (name == findName)
				return true;
		return false;
	} 

	// synchronously populate list and fill data
	virtual void Populate(std::vector<Device*>& devices) = 0;

	// synchronous fetch/update ui state
	// for updates
	// - current ui state is passed in
	// - you update device state
	// - then change anything in ui state which needs updating
	struct UIState
	{
		bool mEnableButtonPressed;
		bool mValueButtonEnabled;
		float mValue;
		// only valid for UI_GetState
		std::string mText;
		float mMin = 0, mMax = 1, mStep = 0.1f; 
	};
	virtual void GetState(const Device& device, UIState& uiState) = 0;
	virtual void EnabledClicked(Device& device, UIState& uiState) = 0;
	virtual void ValueChanged(Device& device, UIState& uiState) = 0;
	virtual void UpdateState(const Device& srcDevice, Device& dstDevice)
	{
		dstDevice.mEnabled = srcDevice.mEnabled;
		dstDevice.mValue = srcDevice.mValue;
	}

protected:
	Curl& mCurl;
	std::vector<std::string> mEnabledNames;
};
