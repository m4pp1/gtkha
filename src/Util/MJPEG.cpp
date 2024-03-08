#include "Util/MJPEG.h"
#include <sys/socket.h>
#include <arpa/inet.h> // sockaddr_in
#include <unistd.h> // close()

char gBuffer[65536];

// https://gist.github.com/mic159/fa2181a69f9119871b87
void MJPEG::Static_Test()
{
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

                    if (FILE* fout = fopen("test.jpg", "wb"))
                    {
                        fwrite(imgStart, jpegLen, 1, fout);
                        fclose(fout);
                    }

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

    exit(0);
}