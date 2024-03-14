#pragma once
#include "common.h"

class MJPEG
{
public:
    struct HostInfo
    {
        HostInfo(const char* name, const int port)
            : mName(name)
            , mPort(port)
        {
        }

        std::string mName;
        int mPort;
    };

    MJPEG(const HostInfo& HostInfo);
    virtual ~MJPEG();

    static void Static_Test(const HostInfo& HostInfo);

    bool Update();

protected:
    virtual void ParseFrame(const unsigned char* buf, const int len) = 0;

private:
    bool Connect();
    bool ReadBytes();
    void TryDecode();
    void Close();

    void ResetWrite()
    {
        mWrite = mBuffer;
    }

    const HostInfo mHostInfo;

    static constexpr size_t BufferSize = 65536;
    unsigned char mBuffer[BufferSize];
    unsigned char* const mBufEnd;
    unsigned char* mWrite;

    int mSocket = -1;
};

class BufferMJPEG : public MJPEG
{
public:
    BufferMJPEG(const HostInfo& HostInfo) : MJPEG(HostInfo) {}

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
    virtual void ParseFrame(const unsigned char* buf, const int len) override;

private:
    static constexpr size_t JPEGSize = 65536;
    char mJPEG[JPEGSize];
    int mJPEGBytes = 0;
};

class WriterMJPEG : public MJPEG
{
public:
    WriterMJPEG(const HostInfo& HostInfo) : MJPEG(HostInfo) {}

protected:
    virtual void ParseFrame(const unsigned char* buf, const int len) override;
};
