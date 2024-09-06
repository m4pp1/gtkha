#include "Util/MJPEG.h"
#include <sys/socket.h>
#include <arpa/inet.h> // sockaddr_in
#include <unistd.h> // close()
#include <gdk-pixbuf/gdk-pixbuf.h>
#include <sys/resource.h>

const bool MJPEGNoisy = false;
constexpr bool MJPegAsync = true;

MJPEG::MJPEG(const HostInfo& HostInfo)
	: mHostInfo(HostInfo)
	, mBufEnd(&mBuffer[BufferSize])
{
}

MJPEG::~MJPEG()
{
	if (mSocket != -1)
		Close();
}

bool MJPEG::Update(bool processAllPendingFrames)
{
	if (mSocket == -1)
		Connect();

	if (mSocket != -1)
	{
		bool done = false;
		while(!done)
		{
			bool gotData = false;
			if (ReadBytes(gotData) == false)
			{
				Close();
				assert(!gotData); // expected to fall through into next check and abort
			}

			if (!gotData)
			{
				done = true;
				break;
			}

			TryDecode();

			if (!processAllPendingFrames)
				done = true;
		}
	}

	return (mSocket != -1);
}

bool MJPEG::Connect()
{
	assert(mSocket == -1);
	mSocket = socket(AF_INET, SOCK_STREAM | (MJPegAsync ? SOCK_NONBLOCK : 0), 0);
	if (mSocket != -1)
	{
		const char* Name = mHostInfo.mName.c_str();
		const int Port = mHostInfo.mPort;

		sockaddr_in remote;
		remote.sin_family = AF_INET;
		remote.sin_port = htons(Port);
		remote.sin_addr.s_addr = inet_addr(Name); // TODO: name resolution

		int result = connect(mSocket, (sockaddr*)&remote, sizeof(remote));
		if (MJPEGNoisy && result == -1)
			printf("errno after connect(): %d\n", errno);
		if (result == -1 && errno != EINPROGRESS) // EINPROGRESS=115
		{
			printf("MJPEG: connect(host:%s,port:%d) failed\n", Name, Port);
			Close();
		}

		ResetWrite();
	}

	return (mSocket != -1);
}

bool MJPEG::ReadBytes(bool& gotData)
{
	const int numLeft = mBufEnd - mWrite;
	if (numLeft == 0)
	{
		printf("MJPEG: buffer exhausted\n"); // TODO: flush? or just give up
		return false;
	}

	int numRead = recv(mSocket, mWrite, numLeft, 0);
	gotData = (numRead > 0);
	if (MJPEGNoisy)
		printf("after recv() numRead=%d, errno=%d\n", numRead, errno);
	if (numRead < 0)
	{
		// 11=EAGAIN (try recv() again). for me EWOULDBLOCK==EAGAIN, but 'man' says handle both
		if (MJPegAsync && (errno == EAGAIN || errno == EWOULDBLOCK))
		{
			if (MJPEGNoisy)
				printf("MJPEG: connecting/wouldblock...\n"); // can't distinguish these currently

			return true;
		}

		printf("MJPEG: recv() error %d\n", errno); // some other error, eg. 113=EHOSTUNREACH (strictly, this is noisy, but i'd rather know)
		return false;
	}
	else if (numRead  == 0)
	{
		printf("MJPEG: recv() socket closed\n");
		return false;
	}

	mWrite += numRead;

	if (MJPEGNoisy)
		printf("read %d bytes\n", numRead);

	return true;
}

// thanks https://gist.github.com/mic159/fa2181a69f9119871b87
void MJPEG::TryDecode()
{
	unsigned char* imgStart = nullptr;
	unsigned char* imgEnd = nullptr;
	int numBytes = mWrite - mBuffer;
	for(unsigned char* c = mBuffer; c < mWrite - 1; ++c)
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

		if (MJPEGNoisy)
			printf("got jpeg frame! %d bytes\n", jpegLen);

		// parse image, so we can reuse our buffer
		ParseFrame(imgStart, jpegLen);

		// reset buffer with remainder
		unsigned char* nextStart = imgEnd;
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

//
//
//

void BufferMJPEG::ParseFrame(const unsigned char* buf, const int len)
{
	assert(len <= JPEGSize);
	memcpy(mJPEG, buf, len);
	mJPEGBytes = len;
}

//
//
//

void WriterMJPEG::ParseFrame(const unsigned char* buf, const int len)
{
	if (FILE* fout = fopen("test.jpg", "wb"))
	{
		fwrite(buf, len, 1, fout);
		fclose(fout);
	}

	#if 0 // #include <gdk-pixbuf/gdk-pixbuf.h>
	if (GdkPixbufLoader* loader = gdk_pixbuf_loader_new())
	{
		gboolean ok = gdk_pixbuf_loader_write(loader, (guint8*)buf, len, NULL);
		gdk_pixbuf_loader_close(loader, NULL); // documentation says close before get_pixbuf

		if (ok)
		{
			if (GdkPixbuf* pixbuf = gdk_pixbuf_loader_get_pixbuf(loader))
			{
				// GtkWidget* image = gtk_image_new_from_pixbuf (pixbuf);

				//g_object_unref(pixbuf); // don't free the pixbuf, the loader owns it. free the loader instead
			}
		}
		g_object_unref(loader);
	}
	#endif
}

//
//
//

void MJPEG::Static_Test(const HostInfo& HostInfo)
{
	WriterMJPEG test(HostInfo);
	while (test.Update(false))
	{
		rusage r_usage;
		getrusage(RUSAGE_SELF,&r_usage);
		printf("Memory usage: %ld kilobytes\n",r_usage.ru_maxrss);
	}

	exit(0);
}    
