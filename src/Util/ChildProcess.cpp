#include "Util/ChildProcess.h"
#include <unistd.h>
#include <signal.h>
#include <wordexp.h>
#include <dirent.h>
#include <sys/wait.h>

ChildProcess::ChildProcess(const char** childArgs, const char* killChildName)
{
	if (killChildName)
	{
		printf("[FORK] attempting kill of %s\n", killChildName);
		pid_t pid = FindPID(killChildName);
		if (pid != -1)
			kill(pid, SIGKILL);
	}

	mPID = fork();
	if (mPID > 0)
	{
		// anything we want to do in this process
		printf("[FORK] parent launched child with pid %d\n", mPID);
	}
	else if (mPID == 0)
	{
		wordexp_t p = { 0 };
		// ~ is a per-shell feature: the os doesn't resolve it, so we must
		const char* firstArg = childArgs[0];
		if (*firstArg == '~')
		{
			printf("[FORK] resolving ~ in %s\n", firstArg);

			wordexp(firstArg, &p, 0);

			childArgs[0] = p.we_wordv[0];
		}

		// child process
		printf("[FORK] running as child: ");
		for(const char** arg = childArgs; *arg; ++arg)
			printf("%s ", *arg);
		printf("\n");

		execvp(childArgs[0], (char**)childArgs);

		// should only get here if error
		wordfree(&p);
		perror("[FORK] execvp failed");

		// exit the forked thread or it will continue running main()
		_exit(1);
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

pid_t ChildProcess::FindPID(const char* findName) const
{
	pid_t pid = -1;
	if (DIR* dir = opendir("/proc"))
	{
		char buf[1024]; // arbitrarily large buffer probably enough to hold a command line

		while (struct dirent* entry = readdir(dir))
		{
			const char* entryName = entry->d_name;
			if (isdigit(entryName[0]))
			{
				bool found = false;

				char path[256];
				snprintf(path, sizeof(path), "/proc/%s/cmdline", entry->d_name);
				
				// note:
				// - cmdline is a virtual file, you can't fseek(SEEK_END) & ftell() it
				// - it contains every parameter, delimited by a \0
				if (FILE* fin = fopen(path, "r"))
				{
					size_t size = fread(buf, 1, sizeof(buf), fin);
					char* bufend = buf + size;
					for(char* c = buf; c < bufend; c += strlen(c) + 1)
					{
						// if *any* parameter matches our search, we call that a success
						if (!strcmp(c, findName))
						{
							pid = (pid_t)atoi(entryName);
							found = true;
						}
					}
					fclose(fin);
				}

				if (found)
					break;
			}
		}
		closedir(dir);
	}
	return pid;
}
