#pragma once
#include "common.h"

// abstract representation of a hierarchy node
// - interface should be close to ConfigFile and LayoutReader as that simplifies refactoring
// - intention is that various loaders produce this as output, then we can read it with common code
//   rather than we have a loader with a complicated virtual interface
// - any concept of structure is the responsibility of the loader or parser of this data
//   we won't attempt to describe schemas
struct HNode
{
    HNode();
    ~HNode();

    std::string mName;
    const char* GetID() const { return mName.c_str(); } // TODO: Reader::CreateDeviceFromHNode() assumes this will be a fully qualified thing (ie. including parents)

    // ini style key/value pairs
    struct KeyValue
    {
        KeyValue(const char* key, const char* value)
            : mKey(key)
            , mValue(value)
        {
        }

        std::string mKey;
        std::string mValue; // just store strings, let's not get into abstracting child nodes here
    };
    std::vector<KeyValue> mKeyValues;
    void        AddKeyValue(const char* key, const char* value) { mKeyValues.push_back(KeyValue(key, value)); }
    const char* GetValue(const char* key) const;
    void        GetBool(const char* key, bool& flag) const;

    // slight yaml deviation; the name of the child is stored within that child
    std::vector<HNode*> mChildren;
    void        AddChild(HNode* child) { mChildren.push_back(child); assert(child->mParent == nullptr); child->mParent = this; }

    HNode* mParent;
};
