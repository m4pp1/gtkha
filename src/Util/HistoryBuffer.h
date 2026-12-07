#pragma once
#include <common.h>
#include <array>

class HistoryBuffer
{
public:
	static constexpr size_t MaxLines = 4;
	static constexpr size_t LineBufferChars = 256;

	HistoryBuffer();

	void Reset();

	void Add(const char* text);

	std::string GetAll() const;
	const char* GetLastLine() const { return mResult.mBuf; }

private:
	void ScrollUp();

	struct Line
	{
		Line() { Reset(); }
		void Reset()
		{
			memset(mBuf, 0, sizeof(mBuf));
			mWrite = 0;
		};

		char mBuf[LineBufferChars + 1];
		int mWrite;
	};

	std::array<Line, MaxLines> mLines; // flat array with inline buffer: kiss
	Line mResult;
};