#include "Util/ChildProcess.h"
#include <unistd.h>
#include <signal.h>
#include <sys/wait.h>

ChildProcess::ChildProcess(const char** childArgs, const char* killCmd)
{
    if (killCmd)
    {
        system(killCmd);
    }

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

bool ChildProcess::IsRunning() const
{
    if (mPID > 0)
    {
        // handle process being stuck in "defunct" state
        while(waitpid(-1, 0, WNOHANG) > 0)
        {
            // Wait for defunct....
        }

        // send process a signal (note: not SIGKILL)
        // man: If sig is 0, then no signal is sent, but error checking is still performed; this can be used to check for the existence of a process ID or process group ID
        int signal = 0; 
        int ret = kill(mPID, signal);
        return ret == 0;
    }

    return false;
}
