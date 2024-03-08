#include "Util/MJPEG.h"
#include <sys/socket.h>
#include <arpa/inet.h> // sockaddr_in
#include <unistd.h> // close()
#include <gdk-pixbuf/gdk-pixbuf.h>

char gBuffer[65536];

MJPEG::MJPEG()
    : mBufEnd(&mBuffer[BufferSize])
{
}

MJPEG::~MJPEG()
{
    if (mSocket != -1)
        Close();
}

bool MJPEG::Update()
{
    if (mSocket == -1)
        Connect();

    if (mSocket != -1)
        if (ReadBytes())
            TryDecode();
        else
            Close();

    return (mSocket != -1);
}

bool MJPEG::Connect()
{
    assert(mSocket == -1);
    mSocket = socket(AF_INET, SOCK_STREAM, 0);
    if (mSocket != -1)
    {
        sockaddr_in remote;
        remote.sin_family = AF_INET;
        remote.sin_port = htons(8081);
        remote.sin_addr.s_addr = inet_addr("192.168.86.204");

        if (connect(mSocket, (sockaddr*)&remote, sizeof(remote)) == -1)
        {
            printf("MJPEG: connect() failed\n");
            Close();
        }

        ResetWrite();
    }

    return (mSocket != -1);
}

bool MJPEG::ReadBytes()
{
    const int numLeft = mBufEnd - mWrite;
    if (numLeft == 0)
    {
        printf("MJPEG: buffer exhausted\n");
        return false;
    }

    int numRead = recv(mSocket, mWrite, numLeft, 0);
    if (numRead < 0)
    {
        printf("MJPEG: recv() error\n");
        return false;
    }
    else if (numRead  == 0)
    {
        printf("MJPEG: recv() socket closed\n");
        return false;
    }

    mWrite += numRead;
    printf("read %d bytes\n", numRead);
    return true;
}

void MJPEG::TryDecode()
{
    char* imgStart = nullptr;
    char* imgEnd = nullptr;
    for(char* c = mBuffer; c < mWrite - 1; ++c)
    {
        if (c[0] == 0xff)
        {
            if (c[1] == 0xd8)
            {
                imgStart = c;
            }
            else if (c[1] == 0xd9)
            {
                imgEnd = c + 2;
                break;
            }
        }
    }

    if (imgStart && imgEnd)
    {
        int jpegLen = imgEnd - imgStart;
        printf("got jpeg frame! %d bytes\n", jpegLen);

        // copy to buffer, so we can reset it now
        // this could be a virtual function call
        assert(jpegLen <= JPEGSize);
        memcpy(mJPEG, imgStart, jpegLen);
        mJPEGBytes = jpegLen;

        // legacy
        Static_ParseFrame(imgStart, jpegLen);

        // reset buffer with remainder
        char* nextStart = imgEnd;
        int nextLen = mWrite - nextStart;

        ResetWrite();
        memcpy(mWrite, nextStart, nextLen);
        mWrite = mBuffer + nextLen;
    }
}

void MJPEG::Close()
{
    assert(mSocket != -1);

    close(mSocket);
    mSocket = -1;
}

// https://gist.github.com/mic159/fa2181a69f9119871b87
void MJPEG::Static_Test()
{
    #if 1
    MJPEG test;
    while (test.Update())
        ;
    #else
    const int af = AF_INET;/*AF_UNIX*/;
    int sockfd;
    if ((sockfd = socket(af, SOCK_STREAM, 0)) != -1)
    {
        sockaddr_in remote;
        remote.sin_family = af;
        remote.sin_port = htons(8081);
        remote.sin_addr.s_addr = inet_addr("192.168.86.204");

        if (connect(sockfd, (sockaddr*)&remote, sizeof(remote)) != -1)
        {
            char* buf = gBuffer;
            char* tail = buf;
            char const* bufEnd = buf + sizeof(gBuffer);
            while(true)
            {
                const int numLeft = bufEnd - tail;
                if (numLeft == 0)
                {
                    printf("buffer exhausted\n");
                    break;
                }

                int numRead = recv(sockfd, tail, numLeft, 0);
                if (numRead < 0)
                {
                    printf("error\n");
                    break;
                }
                else if (numRead  == 0)
                {
                    printf("socket closed\n");
                    break;
                }
                tail += numRead;
                printf("read %d bytes\n", numRead);

                char* imgStart = nullptr;
                char* imgEnd = nullptr;
                for(char* c = buf; c < tail - 1; ++c)
                {
                    if (c[0] == 0xff)
                    {
                        if (c[1] == 0xd8)
                        {
                            imgStart = c;
                        }
                        else if (c[1] == 0xd9)
                        {
                            imgEnd = c + 2;
                            break;
                        }
                    }
                }

                if (imgStart && imgEnd)
                {
                    int jpegLen = imgEnd - imgStart;
                    printf("got jpeg frame! %d bytes\n", jpegLen);

                    Static_ParseFrame(imgStart, jpegLen);

                    char* nextStart = imgEnd;
                    int nextLen = tail - nextStart;

                    buf = gBuffer;
                    memcpy(buf, nextStart, nextLen);
                    tail = buf + nextLen;
                }
            };
        }
        else
            printf("connect() failed: %s\n", strerror(errno));

        close(sockfd);
    }
    else
        printf("socket() failed: %s\n", strerror(errno));
    #endif    

    exit(0);
}    

void MJPEG::Static_ParseFrame(const char* buf, const int len)
{
    if (FILE* fout = fopen("test.jpg", "wb"))
    {
        fwrite(buf, len, 1, fout);
        fclose(fout);
    }

    if (GdkPixbufLoader* loader = gdk_pixbuf_loader_new())
    {
        if (gboolean ok = gdk_pixbuf_loader_write(loader, (guint8*)buf, len, NULL))
        {
            if (GdkPixbuf* pixbuf = gdk_pixbuf_loader_get_pixbuf(loader))
            {
                // GtkWidget* image = gtk_image_new_from_pixbuf (pixbuf);

                g_object_unref(pixbuf);
            }
        }
        gdk_pixbuf_loader_close(loader, NULL);
    }
}
