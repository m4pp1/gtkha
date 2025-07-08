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
		flag = atoi(value) || !strcmp(value, "true");
}

std::string HNode::GetFullPath() const
{
	std::vector<std::string> names;
	for(const HNode* hNodeVisit = this; hNodeVisit; hNodeVisit = hNodeVisit->mParent)
	{
		if (names.size())
			names.push_back(".");

		names.push_back(hNodeVisit->mName);
	}

	std::string fullName;
	for(std::vector<std::string>::reverse_iterator iter = names.rbegin(); iter != names.rend(); ++iter)
		fullName.append(*iter);

	return fullName;
}
