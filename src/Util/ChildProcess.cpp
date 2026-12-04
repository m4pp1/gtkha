#include "Util/ChildProcess.h"
#include <unistd.h>
#include <signal.h>
#include <wordexp.h>
#include <dirent.h>
#include <sys/wait.h>

ChildProcess::ChildProcess(const char* id, const char** childArgs, const char* killChildName)
	: mID(id)
{
	if (killChildName)
	{
		printf("[FORK-%s] attempting kill of %s\n", id, killChildName);
		while(true)
		{
			pid_t pid = FindPID(killChildName);
			if (pid != -1)
			{
				printf("[FORK-%s] killing pid %d\n", id, pid);
				while(true) 
				{
					int ret = kill(pid, SIGKILL);

					constexpr useconds_t sleepMS = 100;
					usleep(sleepMS * 1000);

					if (errno == ESRCH)
					{
						printf("[FORK-%s] killed\n", id);
						break;
					}

					if (ret != 0)
					{
						printf("[FORK-%s] kill() failed with %d: abort\n", id, ret);
						break;
					}

					printf("[FORK-%s] retry\n", id);
				}
			}
			else
			{
				printf("[FORK-%s] no pid found\n", id, pid);
				break;
			}
		}
	}

	// we can run all python instances with -u, or just set this and it will propogate
	setenv("PYTHONUNBUFFERED", "1", 1);

	ForkChild(id, childArgs);
	sleep(1);
}

void ChildProcess::ForkChild(const char* id, const char** childArgs)
{
	mPID = fork();
	if (mPID > 0)
	{
		// anything we want to do in this process
		printf("[FORK-%s] parent launched child with pid %d\n", id, mPID);
	}
	else if (mPID == 0)
	{
		printf("[FORK-%s] running as child, initial args: ", id);
		for(const char** arg = childArgs; *arg; ++arg)
			printf("%s ", *arg);
		printf("\n");

		wordexp_t p = { 0 };
		// ~ is a per-shell feature: the os doesn't resolve it, so we must
		const char* firstArg = childArgs[0];
		if (*firstArg == '~')
		{
			printf("[FORK-%s] resolving ~ in %s\n", id, firstArg);

			wordexp(firstArg, &p, 0);

			childArgs[0] = p.we_wordv[0];
		}

#if 1
		// wrap through prefixed_run
		printf("[FORK-%s] building new args...\n", id);
		std::vector<const char*> newChildArgs;
		newChildArgs.push_back("./scripts/prefixed_run.py");
		char childName[256];
		sprintf(childName, "%s-%d", id, getpid());
		newChildArgs.push_back(childName);
		for(const char** arg = childArgs; *arg; ++arg)
		{
			//printf("[FORK-%s] add %s\n", id, *arg);
			newChildArgs.push_back(*arg);
		}
		newChildArgs.push_back(nullptr);
		childArgs = newChildArgs.data();
		printf("[FORK-%s] done\n", id);
#endif
		
		// child process
		printf("[FORK-%s] launching: ", id);
		for(const char** arg = childArgs; *arg; ++arg)
			printf("%s ", *arg);
		printf("\n");

		execvp(childArgs[0], (char**)childArgs);

		// should only get here if error
		wordfree(&p);
		char err[256];
		sprintf(err, "[FORK-%s] execvp failed", id);
		perror(err);

		// exit the forked thread or it will continue running main()
		_exit(1);
	}
}

ChildProcess::~ChildProcess()
{
	if (mPID > 0)
	{
		printf("[FORK-%s] killing child\n", mID);
		kill(mPID, SIGKILL);
	}
}

bool ChildProcess::WaitForRunning() const
{
	for(int i = 0; i < 3; i++)
	{
		printf("[FORK-%s]: WaitForRunning %d\n", mID, i);
		sleep(1);
		if (IsRunning())
			return true;
	}

	return false;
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

					if (found)
					{
						printf("found pid %d, string:", pid);
						for(char* c = buf; c < bufend; c += strlen(c) + 1)
							printf("%s ", c);
						printf("\n");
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
