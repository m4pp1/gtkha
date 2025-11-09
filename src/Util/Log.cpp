// https://opensource.com/article/19/9/linux-terminal-colors
#include "Util/Log.h"
#include <stdarg.h>

void warn(const char* format, ...)
{
	va_list args;
	va_start(args, format);

	char szBuffer[2048];
	vsnprintf(szBuffer, sizeof(szBuffer), format, args);

	printf("\e[34mWARNING: %s\e[0m", szBuffer);

	va_end(args);
}
