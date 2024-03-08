#pragma once
#include "common.h"

class MJPEG
{
public:
    MJPEG();
    ~MJPEG();

    static void Static_Test();
    static void Static_ParseFrame(const char* buf, const int len);

    bool Update();
    const char* GetFrame(size_t& outNumBytes)
    {
        if (mJPEGBytes)
        {
            outNumBytes = mJPEGBytes;
            mJPEGBytes = 0;
            return mJPEG;
        }

        return nullptr;
    }

private:
    bool Connect();
    bool ReadBytes();
    void TryDecode();
    void Close();

    void ResetWrite()
    {
        mWrite = mBuffer;
    }

    static constexpr size_t BufferSize = 65536;
    char mBuffer[BufferSize];
    char* const mBufEnd;
    char* mWrite;

    static constexpr size_t JPEGSize = 65536;
    char mJPEG[JPEGSize];
    int mJPEGBytes = 0;

    int mSocket = -1;
};
