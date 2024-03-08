#pragma once
#include "common.h"

class MJPEG
{
public:
    static void Static_Test();
    static void Static_ParseFrame(const char* buf, const int len);
};