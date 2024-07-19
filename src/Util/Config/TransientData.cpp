#include "Util/Config/TransientData.h"
#include "Util/Config/ConfigFile.h"

void TransientConfig::Init(const char* filename)
{
    mFilename = filename;

    ConfigFile config(filename);
    for(const ConfigFileSection& inSection : config.GetSections())
    {
        Section section;
        section.mName = inSection.m_name;

        for(const ConfigFileKeyValue& inKeyValue : inSection.m_keys)
            section.AddKeyValue(inKeyValue.m_key.c_str(), inKeyValue.m_value.c_str());

        mSections.push_back(section);
    }
}

const char* TransientConfig::ReadValue(const char* sectionName, const char* key) const
{
    for(const Section& section : mSections)
        if (section.mName == sectionName)
            for(const KeyValue& keyValue : section.mKeys)
                if (keyValue.mKey == key)
                    return keyValue.mValue.c_str();

    return nullptr;
}

void TransientConfig::SetValue(const char* sectionName, const char* key, const char* value)
{
    mDirty = true;
    
    for(Section& section : mSections)
    {
        if (section.mName == sectionName)
        {
            for(KeyValue& keyValue : section.mKeys)
            {
                if (keyValue.mKey == key)
                {
                    // update key value
                    keyValue.mValue = value;
                    return;
                }
            }
            
            // add key
            section.AddKeyValue(key, value);
            return;
        }
    }

    // add section and key
    Section section;
    section.mName = sectionName;
    section.AddKeyValue(key, value);
    mSections.push_back(section);
}

void TransientConfig::Flush()
{
    if (mFilename)
    {
        if (mDirty)
        {
            mDirty = false;

            if (FILE* fout = fopen(mFilename, "wt"))
            {
                fprintf(fout, "# not intented for editing by humans, content will be stomped at runtime\n\n");

                for(const Section& section : mSections)
                {
                    fprintf(fout, "[%s]\n", section.mName.c_str());

                    for(const KeyValue& keyValue : section.mKeys)
                        fprintf(fout, "%s=%s\n", keyValue.mKey.c_str(), keyValue.mValue.c_str());

                    fprintf(fout, "\n", section.mName.c_str());
                }

                fclose(fout);        
            }
        }
    }
    else
        assertm(false, "TransientConfig::Flush() called without Init()");
}
