#include "Util/Config/HNode.h"

HNode::HNode()
    : mParent(nullptr)
{
}

HNode::~HNode()
{
    for(HNode* child : mChildren)
        delete child;
    mChildren.clear();
}

const char* HNode::GetValue(const char* key) const
{
    for(const KeyValue& keyValue : mKeyValues)
        if (keyValue.mKey == key)
            return keyValue.mValue.c_str();

    return nullptr;
}

void HNode::GetBool(const char* key, bool& flag) const
{
    if (const char* value = GetValue(key))
        flag = atoi(value);
}
