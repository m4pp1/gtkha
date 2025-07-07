#pragma once
#include "common.h"

//#define MESSAGE_DEBUG

#ifdef MESSAGE_DEBUG
constexpr bool MessageLoggingEnabled = true;
#else
constexpr bool MessageLoggingEnabled = false;
#endif
