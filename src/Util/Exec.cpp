#include "Util/Exec.h"
#include "Util/Log.h"
#include <stdlib.h>

// private
namespace Exec
{
	typedef std::map<std::string, Bang> TMap;
	constexpr bool Noisy = false;

	TMap m_bangs;

	int ExecToBuffer(const char* cmd, char** outBytes, size_t& outSize)
	{
		int ret = -1;
		*outBytes = nullptr;
		outSize = 0;

		if (FILE* pipe = popen(cmd, "r"))
		{
			const size_t DefaultSize = 8192;

			char* buffer = (char*)malloc(DefaultSize);
			size_t bufferSize = DefaultSize;

			size_t readSize = 0;
			while(size_t read = fread(buffer + readSize, 1, DefaultSize, pipe))
			{
				readSize += read;
				if (read == DefaultSize)
				{
					bufferSize += DefaultSize;
					buffer = (char*)realloc(buffer, bufferSize);
				}
			}

			*outBytes = buffer;
			outSize = readSize;

			ret = WEXITSTATUS(pclose(pipe));
		}
		//else printf("popen(%s) failed with %s\n", cmd.c_str(), strerror(errno));

		return ret;
	}

	void BufferToStringArray(const char* bytes, size_t numBytes, TStringArray& outLines)
	{
		const char* buf = bytes;
		const char* bufEnd = bytes + numBytes;

		while(buf < bufEnd)
		{
			const char* end = strchr(buf, '\n');
			if (!end)
				end = bufEnd;

			const size_t len = end - buf;
			std::string line = std::string(buf, len);
			outLines.push_back(line);

			buf += len + 1;
		}
	}

	struct Part
	{
		std::string mCmd;
		bool mBang;
		enum Operator { And, Or, None } mContinueOper;
	};

	// split string, we might have a mix of bangs and shell commands
	static bool Parse(const char* cmd, std::vector<Part>& parts)
	{
		bool allShell = true;
		const char* last = cmd;
		bool inQuotes = false;
		for(const char* c = cmd; true; ++c)
		{
			#if 0
			// intention was that this lets quoted text through unfiltered, it just loses it :P
			// as we don't actually need this functionality yet, and several strings already have quoted text, let's bin the code for now
			if (*c == '"')
				inQuotes = !inQuotes;
			else if (!inQuotes)
			#endif
			{
				Part::Operator oper = Part::Operator::None;
				if (!strncmp(c, "&&", 2))
					oper = Part::Operator::And;
				else if (!strncmp(c, "||", 2))
					oper = Part::Operator::Or;

				if (oper != Part::Operator::None || !*c)
				{
					const char* head = last;
					while(*head == ' ')
						head++;
					
					const char* tail = c;
					while(tail > head && tail[-1] == ' ')
						tail--;

					Part part;
					part.mBang = false;
					part.mContinueOper = oper;

					if (*head == '!')
					{
						allShell = false;
						part.mBang = true;
						head++;
					}

					part.mCmd = std::string(head, tail - head);
					parts.push_back(part);

					if (*c)
						c += 2;

					last = c;
				}
			}

			if (!*c)
				break;
		}

		return allShell;
	}
}

void Exec::RegisterBang(const char* name, Exec::Bang bang)
{
	std::pair<std::string, Bang> pair;
	m_bangs.insert(std::make_pair(std::string(name), bang));
}

int Exec::Run(const char* cmd, bool mute, TStringArray* output)
{
	int ret = 0;

	// split command into parts
	std::vector<Part> parts;
	bool allShell = Parse(cmd, parts);

	// if it's all shell, we can re-merge it back into one, to reduce our shell calls
	if (parts.size() > 1 && allShell)
	{
		Part one;
		one.mCmd = cmd;
		one.mBang = false;
		one.mContinueOper = Part::Operator::None;

		parts.clear();
		parts.push_back(one);
	}

	// process parts
	for(const Part& part : parts)
	{
		bool found_bang = false;
		const char* cmd = part.mCmd.c_str(); // clumsy overload of a local to avoid changing a bunch of code
		ret = 0;

		if (part.mBang)
		{
			const char* bang = cmd;
			const char* args = strchr(bang, ' ');
			int bangLen = strlen(bang);
			if (args)
			{
				bangLen = args - bang;
				args++;
			}

			std::string stlBang = std::string(bang, bangLen);
			std::string stlArgs = std::string(args ? args : "");

			TMap::const_iterator iter = m_bangs.find(stlBang.c_str());
			if (iter != m_bangs.end())
			{
				found_bang = true;
				ret = iter->second(stlArgs.c_str(), output);
			}
			else
			{
				warn("%s bang not registered\n", stlBang.c_str()); // this needn't be an error, but it can be a useful debug
				#if 0 // removing: i'm not sure this is helpful when we're chaining commands
				ret = -1; // some error
				#endif
			}
		}
		else
		{
			if (output)
			{
				char* buffer;
				size_t numRead;
				int ret = ExecToBuffer(cmd, &buffer, numRead);

				output->clear();
				if (numRead)
					BufferToStringArray(buffer, numRead, *output);

				free(buffer);
			}
			else
			{
				std::string stlcmd(cmd);

				if (mute)
					stlcmd += " > /dev/null";

				ret = system(stlcmd.c_str());
			}
		}

		if (Noisy)
			warn("Exec::Run(%s) returned %d (found_bang=%d)\n", cmd, ret, found_bang);

		if (part.mContinueOper == Part::Operator::And && ret)
		{
			break;
		}
	}

	return ret;
}
