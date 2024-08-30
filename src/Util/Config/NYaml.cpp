#include "Util/Config/NYaml.h"

// note:
// - per the comment in the .h, this is pretty basic
// - this is a bit obsessive about indentation, i don't think that hurts
// TODO:
// - probably split this up into methods
// - actually handle errors (or exit(), that's fine) rather than just asserting, ie. should roughly work outside debug
// - all asserts should print the lineNum and text which we broke on (and the problem)
class NYamlLoader
{
public:
    NYamlLoader(const char* filename)
        : mRoot(nullptr)
    {
        if (FILE* fin = fopen(filename, "rt"))
        {
            HNode* currNode = mRoot = new HNode;
            std::vector<int> indentStack; // non-recursive implementation, so we need a stack
            bool expectingIndent = false;
            int expectedIndent = 0;
            int lineNum = 1;

            while (!feof(fin))
            {
                char line[512];

                // note: this will comment strip, remove trailing whitespace, and skip blank lines
                if (fgets(line, sizeof(line), fin) && strlen(line) && SanitiseLine(line))
                {
                    // count line indentation (we don't tolerate \t, per yaml)
                    char* start = line;
                    int lineIndent = 0;
                    while(*start == ' ')
                    {
                        lineIndent++;
                        start++;
                    }

                    // handle outdent
                    if (lineIndent < expectedIndent)
                    {
                        do
                        {
                            assert(indentStack.size());
                            expectedIndent = indentStack.back();
                            indentStack.pop_back();

                            assert(currNode);
                            currNode = currNode->mParent;
                        } while(expectedIndent != lineIndent);
                    }
                    else
                    // handle indent
                    if (lineIndent > expectedIndent)
                    {
                        assert(expectingIndent);
                        expectedIndent = lineIndent;
                        expectingIndent = false;
                    }

                    // (probably) found dictionary
                    if (start[strlen(start)-1] == ':')
                    {
                        // another section at the same level with no lines (or no valid lines) inbetween
                        if (indentStack.size() && indentStack.back() == lineIndent)
                        {
                            assert(expectingIndent);
                            indentStack.pop_back();
                            assert(currNode);
                            currNode = currNode->mParent;
                        }

                        // no attempt to strip any invalid characters or trailing whitespace
                        HNode* child = new HNode;
                        child->mName = std::string(start, strlen(start)-1);
                        currNode->AddChild(child);
                        currNode = child;

                        indentStack.push_back(lineIndent);
                        expectingIndent = true;
                    }
                    else
                    // (probably) found keyvalue
                    {
                        // (from ConfigFile.h)
                        // split by delimiter
                        char* delimit = strchr(start, ':');

                        char* key = start;
                        char* value = delimit + 1;
                        *delimit = 0;

                        // remove trailing whitespace
                        while(strlen(key) && key[strlen(key)-1] == ' ')
                            key[strlen(key)-1] = 0;
                        assert(strlen(key));

                        // remove leading whitespace
                        while(*value == ' ')
                            value++;

                        // handle quoted values
                        bool leadingQuote = false;
                        bool trailingQuote = false;

                        if (*value == '\"')
                        {
                            leadingQuote = true;
                            value++;
                        }

                        if (strlen(value) && value[strlen(value)-1] == '\"')
                        {
                            trailingQuote = true;
                            value[strlen(value)-1] = 0;
                        }

                        assert(key);
                        assert(value);
                        assert(leadingQuote == trailingQuote);

                        currNode->AddKeyValue(key, value);
                    }
                }

                lineNum++; // don't use 'continue' or this will break :P
            }

            fclose(fin);
        }
    }

    const HNode* GetRoot() const { return mRoot; }

private:
    // from ConfigFile
	bool SanitiseLine(char* line)
	{
		for (size_t end = strlen(line); end > 0 && strchr("\r\n", line[end - 1]); --end)
			line[end - 1] = 0;

		if (char* comment = strchr(line, '#'))
			*comment = 0;

		for (size_t end = strlen(line); end > 0 && line[end - 1] == ' '; --end)
			line[end - 1] = 0;

		return strlen(line);
	}

private:
    HNode* mRoot;
};

const HNode* LoadNYaml(const char* filename)
{
    NYamlLoader loader(filename);    

    return loader.GetRoot();
}
