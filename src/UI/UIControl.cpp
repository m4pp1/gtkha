#include "UI/UIControl.h"

const char* UIWebView::TerminateURL = "die";

bool AlignmentFromString(const char* value, EAlignment& align)
{
	if (value)
	{
		if (!strcmp(value, "left"))
		{
			align = EAlignment::Left;
			return true;
		}
		else if (!strcmp(value, "center") || !strcmp(value, "centre"))
		{
			align = EAlignment::Center;
			return true;
		}
		else if (!strcmp(value, "right"))
		{
			align = EAlignment::Right;
			return true;
		}
	}

	return false;
}


bool OrientationFromString(const char* value, EOrientation& orient)
{
	if (value)
	{
		if (!strcmp(value, "vertical"))
		{
			orient = EOrientation::Vertical;
			return true;
		}
		else if (!strcmp(value, "horizontal"))
		{
			orient = EOrientation::Horizontal;
			return true;
		}
	}

	return false;
}