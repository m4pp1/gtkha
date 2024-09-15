#include "Device/Readers/Reader.h"
#include "Util/ParseText.h"

Device* Reader::CreateDeviceFromHNode(const HNode& deviceNode)
{
	Device* device = CreateDevice();

	// unlike Source classes, where the device ids coming back from populate are not known in advance
	// (eg. a Light doesn't exist, or we have get more lights back than we explicitly requested),
	// we know a Reader class will always have some data, so we can assign the mIniIDs automatically
	device->mIniID = mSectionName + std::string("#") + std::to_string(mNextID);
	device->mName.Set(device->mIniID);

	#ifdef READER_SERIALIZE_PROPERTIES
	bool error = false;
	const char* label = nullptr;
	const PropReflectData& reflectionData = device->GetReflectionData(); // cache this? [per Device::RefreshFrom()]
	for(const PropertyDef& def : reflectionData.mDefs)
	{
		PropertyData* data = (PropertyData*) ((char*)device + def.mOffset); // pointer maths, per Device::RefreshFrom()
		const char* defName = def.mName;
		const int flags = def.mFlags;
		
		if (flags & PropertyDef::Flag_ConfigIgnore)
			;
		else if (const char* text = deviceNode.GetValue(defName))
		{
			switch(def.mType)
			{
			case PropertyType::Bool:
				if (BoolPropertyData* typedData = (BoolPropertyData*)data)
					typedData->Set(!strcmp(text,"true") || atoi(text)==1);
				break;
			case PropertyType::Int:
				if (IntPropertyData* typedData = (IntPropertyData*)data)
					typedData->Set(atoi(text));
				break;
			case PropertyType::Float:
				if (FloatPropertyData* typedData = (FloatPropertyData*)data)
					typedData->Set(atof(text));
				break;
			case PropertyType::FixedString:
				if (FixedStringPropertyData* typedData = (FixedStringPropertyData*)data)
				{
					label = text;
					if (flags & PropertyDef::Flag_ConfigParseText)
						typedData->Set(ParseText(text));
					else
						typedData->Set(text);
				}
				break;
			default:
				printf("unhandled type: %d\n", (int)def.mType); // eg. definitely don't know how to parse enums
				break;
			}
		}
		else if (flags & PropertyDef::Flag_ConfigMandatory)
		{
			printf("%s: missing param from section=%s (label=%s)\n", defName, deviceNode.GetID(), label); // TODO: config file name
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

	if (Read(deviceNode, device))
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
