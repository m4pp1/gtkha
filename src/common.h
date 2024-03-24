#pragma once

#include <stdio.h>
#include <assert.h>
#include <string.h>

#include <vector>
#include <map>
#include <algorithm>
#include <string>

// https://stackoverflow.com/questions/3692954/add-custom-messages-in-assert
#define assertm(cond, fmt, ...) assert( cond || !fprintf(stderr, fmt, ##__VA_ARGS__))
