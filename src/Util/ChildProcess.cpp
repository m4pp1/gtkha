#include "Util/ChildProcess.h"
#include <unistd.h>
#include <signal.h>

ChildProcess::ChildProcess(const char** childArgs)
{
    mPID = fork();
    if (mPID > 0)
    {
        // anything we want to do in this process
        printf("[FORK] parent launched child with pid %d\n", mPID);
    }
    else if (mPID == 0)
    {
        // child process
        printf("[FORK] running as child: ");

        for(const char** arg = childArgs; *arg; ++arg)
            printf("%s ", *arg);
        printf("\n");

        execvp(childArgs[0], (char**)childArgs);
    }
}

ChildProcess::~ChildProcess()
{
    if (mPID > 0)
    {
        printf("[FORK] killing child\n");
        kill(mPID, SIGKILL);
    }
}
