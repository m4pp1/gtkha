#include "UI/UIControl.h"

const char* UIWebView::TerminateURL = "die";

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