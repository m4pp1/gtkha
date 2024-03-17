#include "Util/ParseText.h"

std::string ParseText(const std::string& TextIn)
{
    std::string text = TextIn;

    int index;
    while( (index = text.find("\\n")) != -1 )
        text.replace(index, 2, "\n");

    return text;
}
