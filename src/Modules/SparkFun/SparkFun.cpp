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

SparkFunModule::SparkFunModule(const ConfigFile& config, MPDModule* mpd)
    : Module(config)
    , mServer(gChildArgs)
    , mMPD(mpd)
{
    // TODO: tbh could do with a 'killall server.py' on startup
    // or some way of indicating the child task should be killed with the parent task
    // atexit() wasn't triggered when we are killed from the debugger

    // TODO: mpd should become a module, we can resolve it (eg. by name) via some 'dependency' mechanism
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

    char cmdBuffer[256];
    sprintf(cmdBuffer, "./sparkfun/client.py text \"%s        %s\"", timeBuffer, mpdText);
    system(cmdBuffer);
}
