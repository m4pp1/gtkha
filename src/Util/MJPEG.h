#pragma once
#include "common.h"

class MJPEG
{
public:
    MJPEG();
    virtual ~MJPEG();

    static void Static_Test();

    bool Update();

protected:
    virtual void ParseFrame(const char* buf, const int len) = 0;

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

    int mSocket = -1;
};

class BufferMJPEG : public MJPEG
{
public:
    BufferMJPEG() : MJPEG() {}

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

protected:
    virtual void ParseFrame(const char* buf, const int len) override;

private:
    static constexpr size_t JPEGSize = 65536;
    char mJPEG[JPEGSize];
    int mJPEGBytes = 0;
};

class WriterMJPEG : public MJPEG
{
public:
    WriterMJPEG() : MJPEG() {}

protected:
    virtual void ParseFrame(const char* buf, const int len) override;
};
