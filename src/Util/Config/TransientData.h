#pragma once
#include "common.h"

// i want it to be very easy to read/write transient config
// i don't want to use the main config files as i'm worried about corrupting user data
// (mainly; stomping over comments)
// so all transient config will be to a single file
// writing will always be performed from the main thread gtkha (not other threads, or separate scripts)
// to get the simplest implemention of those requirements, we duplicate some of ConfigFile
class TransientConfig
{
public:
	TransientConfig() {}
	void Init(const char* filename);

	const char* ReadValue(const char* sectionName, const char* key) const;
	void SetValue(const char* sectionName, const char* key, const char* value);
	void RemoveKeysBeginning(const char* sectionName, const char* keyStart);

	void Flush();

private:
	struct KeyValue
	{
		std::string mKey, mValue;
	};

	struct Section
	{
		void AddKeyValue(const char* key, const char* value)
		{
			KeyValue keyValue;
			keyValue.mKey = key;
			keyValue.mValue = value;
			mKeys.push_back(keyValue);
		}

		std::string mName;
		std::vector<KeyValue> mKeys;
	};
	const Section* FindSection(const char* sectionName) const;
	Section* FindSection(const char* sectionName)
	{
		const Section* section = ((const TransientConfig*)this)->FindSection(sectionName);
		return const_cast<Section*>(section);
	}

	std::string mFilename;
	bool mDirty = false;
	std::vector<Section> mSections;
};
