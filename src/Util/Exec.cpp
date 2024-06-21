#include "Util/Exec.h"
#include <stdlib.h>

namespace Exec
{
    typedef std::map<std::string, Bang> TMap;

    TMap m_bangs;
}

void Exec::RegisterBang(const char* name, Exec::Bang bang)
{
    std::pair<std::string, Bang> pair;
    m_bangs.insert(std::make_pair(std::string(name), bang));
}

int Exec::Run(const char* cmd, bool mute)
{
    bool found_bang = false;
    int ret;

    if (*cmd == '!')
    {
        const char* bang = cmd + 1;

        TMap::const_iterator iter = m_bangs.find(bang);
        if (iter != m_bangs.end())
        {
            found_bang = true;
            ret = iter->second();
        }
        else
            ret = -1; // some error
    }
    else
    {
        std::string stlcmd(cmd);

        if (mute)
    		stlcmd += " > /dev/null";

    	ret = system(stlcmd.c_str());
    }
    printf("Exec::Run(%s) returned %d (found_bang=%d)\n", cmd, ret, found_bang);

    return ret;
}
