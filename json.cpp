//#include "common.h"
#include "json.h"
#include <string.h>
#include <assert.h>

//
//
//

JsonPair::~JsonPair()
{
    delete key;

    if (isChild)
        delete child;
}

//

const JsonPair* JsonNode::Find(const char* Key) const
{
    for (JsonPair* pair : pairs)
        if (!strcmp(pair->key, Key))
            return pair;

    return nullptr;
}

//

const JsonPair* JsonNode::FindKeyValue(const char* Key) const
{
    const JsonPair* pair = Find(Key);

    return (pair && !pair->isChild) ? pair : nullptr;
}

//

const JsonPair* JsonNode::FindChild(const char* Key) const
{
    const JsonPair* pair = Find(Key);

    return (pair && pair->isChild && pair->child) ? pair : nullptr;
}

//
//
//

JsonNode::~JsonNode()
{
    for (JsonPair* pair : pairs)
        delete pair;
}

//
//
//

bool IsWhiteSpace(const char C)
{
    switch (C)
    {
    case '\r':
    case '\n':
    case '\t':
    case ' ':
        return true;
    }

    return false;
}

//

const char* ReadUntil(const char* Text, const char* Terminators)
{
    while (*Text && strchr(Terminators, *Text) == nullptr)
        Text++;

    return Text;
}

//

const char* StringFromRange(const char* Start, const char* End, char** OutString)
{
    size_t Length = End - Start;
    char* NewString = new char[Length + 1];
    strncpy(NewString, Start, Length);
    NewString[Length] = 0;
    End++;

    *OutString = NewString;

    return End;
}

//

const char* ReadQuotedString(const char* Text, char** OutString)
{
    *OutString = nullptr;

    assert(*Text == '"');
    Text++;

    const char* KeyStart = Text;
    Text = ReadUntil(Text, "\"");

    StringFromRange(KeyStart, Text, OutString);
    Text++;

    while (IsWhiteSpace(*Text))
        Text++;

    return Text;
}

//

const char* SkipWhiteSpace(const char* Text)
{
    while (IsWhiteSpace(*Text))
        Text++;

    return Text;
}

//

const char* DecodeJson_Internal(const char* Text, JsonNode** NodeOut)
{
    if (*Text == '{')
    {
        JsonNode* node = new JsonNode;

        Text++;
        Text = SkipWhiteSpace(Text);

        while (*Text != '}')
        {
            JsonPair* pair = new JsonPair;
            Text = ReadQuotedString(Text, &pair->key);

            assert(*Text == ':');
            Text++;

            Text = SkipWhiteSpace(Text);

            if (*Text == '{')
            {
                pair->isChild = true;
                Text = DecodeJson_Internal(Text, &pair->child);
            }
            else if (*Text == '\"')
            {
                Text = ReadQuotedString(Text, &pair->value);
            }
            else if (*Text == '[')
            {
                // TODO: handle extracting data from (potentially recursive) arrays properly
                int Indent = 0;
                do
                {
                    assert(*Text);
                    if (*Text == '[')
                        Indent++;
                    else if (*Text == ']')
                        Indent--;
                    Text++;
                } while (Indent);

                pair->value = nullptr;
            }
            else
            {
                const char* Start = Text;
                Text = ReadUntil(Text, ",}");
                assert(*Text);
                StringFromRange(Start, Text, &pair->value);
            }

            Text = SkipWhiteSpace(Text);

            if (*Text == ',')
                Text++; // more to do

            Text = SkipWhiteSpace(Text);

            node->pairs.push_back(pair);
        }
        Text++;

        *NodeOut = node;
        return Text;
    }

    return "";
}

//

JsonNode* DecodeJson(const char* Text)
{
    JsonNode* root = nullptr;
    DecodeJson_Internal(Text, &root);
    return root;
}
