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

	// synchronously send command to device
	// device handle is purely used to uniquely identify it
	// does not update Device state (hence: const)
	virtual void Cmd_SetEnabled(const Device& device, bool enabled) = 0;
	virtual void Cmd_SetValue(const Device& device, float value) = 0;

	// update ui state
	// events pass old state in and get new state out
	// events don't update the device state (hence: const)
	struct UIState
	{
		bool mEnableButtonPressed;
		bool mValueButtonEnabled;
		float mValue;
		// only valid for UI_GetState
		std::string mText;
		float mMin = 0, mMax = 1, mStep = 0.1f; 
	};
	virtual void UI_GetState(const Device& device, UIState& uiState) = 0;
	virtual void UI_ClickEnabled(const Device& device, UIState& uiState) = 0;
	virtual void UI_SetValue(const Device& device, UIState& uiState) = 0;

protected:
	Curl& mCurl;
	std::vector<std::string> mEnabledNames;
};
