#pragma once
#include "common.h"
#include <limits.h>

// atoi() return value is generally 0 on parse error (ie. we can't distinguish it from an error case)
// docs actually say error case is undefined
// i'm only interested in int range, but let's duplicate the whole of:
// https://wiki.sei.cmu.edu/confluence/display/c/ERR34-C.+Detect+errors+when+converting+a+string+to+a+number
// possibly the & and return would be better swapped. for now i just want something working :P
inline bool atoi_safe(const char* buf, int& out)
{
    errno = 0;

    char *end;
    const long l = strtol(buf, &end, 10);

    if (end == buf)
        return false;
    else if (*end)
        return false;
    else if ((l == LONG_MIN || l == LONG_MAX) && errno == ERANGE)
        return false;
    else if (l > INT_MAX || l < INT_MIN)
        return false;

    out = l;
    return true;
}
