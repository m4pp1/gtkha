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
	virtual void SetEnabled(const Device& device, bool enabled) = 0;
	virtual void SetValue(const Device& device, float value) = 0;

protected:
	Curl& mCurl;
	std::vector<std::string> mEnabledNames;
};
