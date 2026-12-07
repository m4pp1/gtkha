#include "Util/HistoryBuffer.h"

HistoryBuffer::HistoryBuffer()
{
}

void HistoryBuffer::Reset()
{
	for(Line& line : mLines)
		line.Reset();
	mResult.Reset();
}

void HistoryBuffer::Add(const char* buffer)
{
	Line& lastLine = mLines[MaxLines - 1];
	for(const char* c = buffer; *c; c++)
	{
		switch(*c)
		{
		case '\n':
			ScrollUp();
			break;
		case '\r':
			lastLine.mWrite = 0;
			break;
		default:
			if (lastLine.mWrite == LineBufferChars)
				ScrollUp();
			lastLine.mBuf[lastLine.mWrite++] = *c;
			break;
		}
	}
}

void HistoryBuffer::ScrollUp()
{
	Line& lastLine = mLines[MaxLines - 1];
	mResult = lastLine;

	for(int inLine = 1; inLine < MaxLines; ++inLine)
		mLines[inLine - 1] = mLines[inLine];
	lastLine.Reset();
}

std::string HistoryBuffer::GetAll() const
{
	std::string buf; // dynamic allocation to avoid fixed buffer size: kiss
	for(const Line& line : mLines)
	{
		buf.append(line.mBuf);
		buf.append("\r\n");
	}

	return buf;
}
