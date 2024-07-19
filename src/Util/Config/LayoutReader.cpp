#include "Util/Config/LayoutReader.h"
#include "Util/Config/ConfigFile.h"

const char* LayoutReader::GetID() const
{
    return mSection->m_name.c_str();
}

const char* LayoutReader::GetValue(const char* key) const
{
    return mSection->GetValue(key);
}

void LayoutReader::GetBool(const char* key, bool& flag) const
{
    return mSection->GetBool(key, flag);
}
