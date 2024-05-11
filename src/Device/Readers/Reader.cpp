#include "Device/Readers/Reader.h"
#include "Util/ParseText.h"

void Reader::Static_SplitName(const std::string& sectionName, std::string& reader, int& column)
{
	size_t delimitIndex = sectionName.find_last_of(':');
	reader = sectionName.substr(0, delimitIndex);

	column = 0;
	if (delimitIndex != std::string::npos)
		column = atoi(sectionName.c_str() + delimitIndex + 1);
}

Device* Reader::CreateDeviceFromSection(const ConfigFile::Section& section, const Page* page, int column)
{
	Device* device = CreateDevice();

	device->mColumn = column;

	// unlike Source classes, where the device ids coming back from populate are not known in advance
	// (eg. a Light doesn't exist, or we have get more lights back than we explicitly requested),
	// we know a Reader class will always have some data, so we can assign the mIniIDs automatically
	device->mIniID = mSectionName + std::string("#") + std::to_string(mNextID);
	device->mPropertyData[Prop_Name].SetString(device->mIniID);
	device->mPage = page;

	#ifdef READER_SERIALIZE_PROPERTIES
	bool error = false;
	const char* label = nullptr;
	for(PropertyData& data : device->mPropertyData)
	{
		const PropertyDef* def = data.GetDef();
		const char* defName = def->GetName();
		const int flags = def->GetFlags();
		
		if (flags & PropertyDef::Flag_Ignore)
			;
		else if (const char* text = section.GetValue(defName))
		{
			switch(PropertyDef::EType type = def->GetType())
			{
			case PropertyDef::EType::Bool:
				data.SetBool(!strcmp(text,"true") || atoi(text)==1);
				break;
			case PropertyDef::EType::Int:
				data.SetInt(atoi(text));
				break;
			case PropertyDef::EType::Float:
				data.SetFloat(atof(text));
				break;
			case PropertyDef::EType::String:
				label = text;
				if (flags & PropertyDef::Flag_ParseText)
					text = ParseText(text).c_str();
				data.SetString(text);
				break;
			default:
				printf("unhandled type: %d\n", type); // eg. definitely don't know how to parse enum
				break;
			}
		}
		else if (flags & PropertyDef::Flag_Mandatory)
		{
			printf("%s: missing param from section=%s (label=%s)\n", defName, section.m_name.c_str(), label); // TODO: config file name
			error = true;
		}
	}

	if (error)
	{
		assert(false);
		delete device;
		return nullptr;
	}
	#endif

	if (Read(section, device))
	{
		mNextID++;
	}
	else
	{
		delete device;
		device = nullptr;
	}

	return device;
}
