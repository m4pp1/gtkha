// hopefully we can abstract some of the python venv stuff into here
// rather than having to hardcode paths into the shebang of the .py files

#include "Modules/SparkFun/SparkFun.h"
#include "Modules/MPD/MPD.h"
#include <time.h>

static const char* gChildArgs[] = 
{
    "./sparkfun/server.py",
    nullptr,
};

SparkFunModule::SparkFunModule(const ConfigFile& config)
    : Module(config)
    , mServer(gChildArgs)
{
    mMPD = ModuleRegistry::Static_Find<MPDModule>();

    // TODO: tbh could do with a 'killall server.py' on startup
    // or some way of indicating the child task should be killed with the parent task
    // atexit() wasn't triggered when we are killed from the debugger
}

SparkFunModule::~SparkFunModule()
{
}

void SparkFunModule::Tick()
{
    time_t timer = time(NULL);
    struct tm* tm_info = localtime(&timer);
    char timeBuffer[64];
    strftime(timeBuffer, sizeof(timeBuffer), "%H:%M:%S", tm_info);

    // TODO: check module available
    char mpdText[256] = { 0 };
    if (mMPD)
    {
        const MPDModule::State& mpdState = mMPD->GetState();

        unsigned curr = mpdState.mTimeSecsCur;
        int curr_track = mpdState.mTrackCur;
        int num_tracks = mpdState.mTrackMax;

        sprintf(mpdText, "%02d/%02d %s %4dm%02ds", 
            curr_track >=0 ? (curr_track + 1) : curr_track, num_tracks,
            mpdState.mIsPlaying ? ">" : "\\\"", // we can't print quote or pipe for shell reasons
            curr / 60, curr % 60);
    }

    //
    char temp[64] = {0};
	if (FILE* pipe = popen("./sparkfun/client.py get_temp", "r"))
	{
		char buf[256];
		if (fgets(buf, sizeof(buf), pipe) && strlen(buf) > 1)
        {
            buf[strlen(buf)-1] = 0; // remove \n

            // read temp
            float ftemp = 0;
            sscanf(buf, "%f", &ftemp);

            // format output
            sprintf(temp, "%.02fc", ftemp);
        }
		pclose(pipe);
    }

    //
    char cmdBuffer[256];
    sprintf(cmdBuffer, "./sparkfun/client.py text \"%s %7s%s\"", timeBuffer, temp, mpdText);
    system(cmdBuffer);
}
