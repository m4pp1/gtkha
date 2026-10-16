#include "Util/URLDecode.h"

// basically https://stackoverflow.com/a/14530993
// with inspiration from other answers that it can be done inplace

static const char* gHexChars = "0123456789abcdef";

static bool CharToHex(char& c)
{
	c = tolower(c);

	const char* p = strchr(gHexChars, c);
	if (p)
	{
		c = p - gHexChars;
		return true;
	}

	return false;
}

bool URLDecodeInplace(char* buffer)
{
	for(char* c = buffer; *c; c++)
	{
		if (*c == '%')
		{
			// fetch next characters
			const char* next = c + 1;

			char a = *next++;
			if (!CharToHex(a))
				return false;
			
			char b = *next++;
			if (!CharToHex(b))
				return false;

			// write decoded character back to current position
			*c = (a*16)+b;
			
			// memmove remainder to after c
			char* w = c + 1;
			int len = strlen(next);
			memmove(w, next, len);
			w[len] = 0;
		}
		else if (*c == '+')
			*c = ' ';
	}

	return true;
}
