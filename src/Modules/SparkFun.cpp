// hopefully we can abstract some of the python venv stuff into here
// rather than having to hardcode paths into the shebang of the .py files

#include "Modules/SparkFun.h"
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
}

SparkFunModule::~SparkFunModule()
{
}

void SparkFunModule::Tick()
{
    #if 0
    system("./spark_tick.py");
    #else
    time_t timer = time(NULL);
    struct tm* tm_info = localtime(&timer);
    char timeBuffer[64];
    strftime(timeBuffer, sizeof(timeBuffer), "%H:%M:%S", tm_info);

    char cmdBuffer[256];
    sprintf(cmdBuffer, "./sparkfun/client.py text %s", timeBuffer);
    system(cmdBuffer);
    #endif
}
