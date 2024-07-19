// hopefully we can abstract some of the python venv stuff into here
// rather than having to hardcode paths into the shebang of the .py files

#include "Modules/SparkFun/SparkFunModule.h"
#include "Modules/MPD/MPDModule.h"
#include <time.h>
#include <unistd.h>

// TODO: some way of indicating the child task should be killed with the parent task
// atexit() wasn't triggered when we are killed from the debugger
static const char* gKillCmd = "killall server.py"; // not ideal being unpathed

static const char* gChildArgs[] = 
{
    "./sparkfun/server.py",
    nullptr,
};

REGISTER_MODULE_FACTORY(SparkFun, SparkFunModule, SparkFunModule);

float SparkFunModule::gLum = 0.1f;
bool  SparkFunModule::gLumDirty = false;

SparkFunModule::SparkFunModule(const ModuleSection& moduleConfig, TransientConfig& transientConfig)
    : Module(moduleConfig, transientConfig)
    , mServer(gChildArgs, gKillCmd)
    , mTransientConfig(transientConfig)
{
    mMPD = ModuleRegistry::Static_Find<MPDModule>();

    printf("SparkFun: waiting for server\n");
    sleep(1);
    if (!mServer.IsRunning())
    {
        printf("SparkFun: failed to start server\n");
        exit(1);
    }
    else
    {
        printf("SparkFun: server launched successfully\n");
    }

    Exec::RegisterBang("sparkfun_getlum", Bang_GetLum);
    Exec::RegisterBang("sparkfun_setlum", Bang_SetLum);

    const char* configLum = transientConfig.ReadValue("sparkfun", "lum");
    if (configLum)
    {
        sscanf(configLum, "%f", &gLum);

        Bang_SetLum(configLum, nullptr);
        gLumDirty = false;
    }
}

SparkFunModule::~SparkFunModule()
{
}

// TODO: resolve multithreading bugs
// - Tick() runs client on the main thread
// - bangs  run  client on the worker thread
// mutex seems bad, queueing is probably preferable
// however, iirc get_lum is kinda slow
// note: this bug predates hooking with bangs
void SparkFunModule::Tick()
{
    time_t timer = time(NULL);
    struct tm* tm_info = localtime(&timer);
    char timeBuffer[64];
    strftime(timeBuffer, sizeof(timeBuffer), "%H:%M:%S", tm_info);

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
    if (gLumDirty)
    {
        gLumDirty = false;

        char lumStr[64];
        sprintf(lumStr, "%.02f", gLum);
        mTransientConfig.SetValue("sparkfun", "lum", lumStr);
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

int SparkFunModule::Bang_GetLum(const char* args, Exec::TStringArray* outStrings)
{
    return Exec::Run("./sparkfun/client.py get_lum", false, outStrings);
}

int SparkFunModule::Bang_SetLum(const char* args, Exec::TStringArray* outStrings)
{
    char cmd[512];
    sprintf(cmd, "./sparkfun/client.py set_lum %s", args);
    
    gLum = atof(args);
    gLumDirty = true;

    return Exec::Run(cmd, true, outStrings);
}
