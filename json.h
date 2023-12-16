#ifndef __json_h__
#define __json_h__

    #include <vector>

    struct JsonPair
    {
        JsonPair() : isChild(false) {}
        ~JsonPair();

        char* key;
        bool isChild;
        union
        {
            struct JsonNode* child;
            char* value;
        };
    };

    struct JsonNode
    {
        ~JsonNode();

        const JsonPair* Find(const char* Key) const;
        const JsonPair* FindKeyValue(const char* Key) const;
        const JsonPair* FindChild(const char* Key) const;

        std::vector<JsonPair*> pairs;
    };

    JsonNode* DecodeJson(const char* Text);

#endif