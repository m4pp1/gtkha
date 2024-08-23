#include "Util/Exec.h"
#include <stdlib.h>

namespace Exec
{
    typedef std::map<std::string, Bang> TMap;
    constexpr bool Noisy = false;

    TMap m_bangs;

    int ExecToBuffer(const char* cmd, char** outBytes, size_t& outSize)
    {
        int ret = -1;
        *outBytes = nullptr;
        outSize = 0;

        if (FILE* pipe = popen(cmd, "r"))
        {
            const size_t DefaultSize = 8192;

            char* buffer = (char*)malloc(DefaultSize);
            size_t bufferSize = DefaultSize;

            size_t readSize = 0;
            while(size_t read = fread(buffer + readSize, 1, DefaultSize, pipe))
            {
                readSize += read;
                if (read == DefaultSize)
                {
                    bufferSize += DefaultSize;
                    buffer = (char*)realloc(buffer, bufferSize);
                }
            }

            *outBytes = buffer;
            outSize = readSize;

            ret = WEXITSTATUS(pclose(pipe));
        }
		//else printf("popen(%s) failed with %s\n", cmd.c_str(), strerror(errno));

        return ret;
    }

    void BufferToStringArray(const char* bytes, size_t numBytes, TStringArray& outLines)
    {
        const char* buf = bytes;
        const char* bufEnd = bytes + numBytes;

        while(buf < bufEnd)
        {
            const char* end = strchr(buf, '\n');
            if (!end)
                end = bufEnd;

            const size_t len = end - buf;
            std::string line = std::string(buf, len);
            outLines.push_back(line);

            buf += len + 1;
        }
    }
}

void Exec::RegisterBang(const char* name, Exec::Bang bang)
{
    std::pair<std::string, Bang> pair;
    m_bangs.insert(std::make_pair(std::string(name), bang));
}

int Exec::Run(const char* cmd, bool mute, TStringArray* output)
{
    bool found_bang = false;
    int ret;

    if (*cmd == '!')
    {
        const char* bang = cmd + 1;
        const char* args = strchr(bang, ' ');
        int bangLen = strlen(bang);
        if (args)
            bangLen = args - bang;

        std::string stlBang = std::string(bang, bangLen);
        std::string stlArgs = std::string(args ? args : "");

        TMap::const_iterator iter = m_bangs.find(stlBang.c_str());
        if (iter != m_bangs.end())
        {
            found_bang = true;
            ret = iter->second(stlArgs.c_str(), output);
        }
        else
            ret = -1; // some error
    }
    else
    {
        if (output)
        {
            char* buffer;
            size_t numRead;
            int ret = ExecToBuffer(cmd, &buffer, numRead);

            output->clear();
            if (numRead)
                BufferToStringArray(buffer, numRead, *output);

            delete buffer;

            return ret;
        }
        else
        {
            std::string stlcmd(cmd);

            if (mute)
        		stlcmd += " > /dev/null";

        	ret = system(stlcmd.c_str());
        }
    }
    if (Noisy)
        printf("Exec::Run(%s) returned %d (found_bang=%d)\n", cmd, ret, found_bang);

    return ret;
}
