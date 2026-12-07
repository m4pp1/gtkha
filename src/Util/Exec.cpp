#include "Util/Exec.h"
#include "Util/Log.h"
#include "Util/HistoryBuffer.h"
#include "UI/UIMain.h"
#include <fcntl.h>
#include <stdlib.h>
#include <unistd.h>
#include <atomic>

// private
namespace Exec
{
	typedef std::map<std::string, Bang> TMap;
	constexpr bool Noisy = false;

	TMap m_bangs;

	UIMain*         g_uiMain;
	GtkWindow*      g_mainWindow;
	std::atomic_int g_runContext;

	void Init(UIMain* uiMain, GtkWindow* mainWindow)
	{
		g_uiMain = uiMain;
		g_mainWindow = mainWindow;
	}

	class RunWrapper : public UIDialog::Callback
	{
	public:
		RunWrapper()
		{
			mRunContext = g_runContext++;
		}
		~RunWrapper()
		{
			if (mDialog && !mCancelled)
				g_uiMain->CloseDialog(mDialog);
		}

		void OpenDialog(const char* title)
		{
			UIDialog::Setup setup;

			setup.mTitle = title;
			setup.mButtons = UIDialog::Button_Cancel;
			setup.mCallback = this;
			setup.mNumLines = HistoryBuffer::MaxLines;

			assert(g_uiMain);
			assert(g_mainWindow);
			mDialog = g_uiMain->CreateModalDialog(setup, g_mainWindow);
		}

		bool HasDialog() const { return mDialog != nullptr; }

		int ExecToStringArray(const char* cmd, TStringArray* outLines, bool& outCancelled)
		{
			int ret = -1;
			bool log = (mDialog != nullptr) || false;

			if (log)
				printf("exec-%d: running %s\n", mRunContext, cmd);

			// note: elsewhere PYTHONUNBUFFERED is setenv()d
			if (FILE* pipe = popen(cmd, "r"))
			{
				int fileNo = fileno(pipe);
				fcntl(fileNo, F_SETFL, O_NONBLOCK);

				while(true)
				{
					static constexpr size_t LineBufferChars = 256;
					char buf[LineBufferChars + 1];

					ssize_t r = read(fileNo, buf, LineBufferChars);
					if (r == -1 && errno == EAGAIN)
					{
						// no data
						//if (mDialog) printf("exec: no data\n");
					}
					else if (r > 0)
					{
						// data
						buf[r] = 0;

						if (log)
							printf("exec-%d: got {%s}\n", mRunContext, buf);
						if (mDialog)
						{
							mHistory.Add(buf);
							g_uiMain->SetDialogLabel(mDialog, mHistory.GetAll().c_str());
						}
						if (outLines)
							outLines->push_back(buf);
					}
					else
					{
						// pipe closed
						if (log)
							printf("exec-%d: pipe closed\n", mRunContext);
						break;
					}

					if (mCancelled)
					{
						outCancelled = true;
						break;
					}
				}

				ret = WEXITSTATUS(pclose(pipe));
			}
			//else printf("popen(%s) failed with %s\n", cmd.c_str(), strerror(errno));

			return ret;
		}

	private:
		virtual void DialogCallback(int button) override
		{
			assert(button == UIDialog::Button_Cancel);
			mCancelled = true;
		}

		bool mCancelled = false;
		UIDialog* mDialog = nullptr;
		int mRunContext;
		HistoryBuffer mHistory;
	};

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
		bool inQuotes = false, lastWasEscape = false;
		for(const char* c = cmd; true; ++c)
		{
			if (*c == '"' && !lastWasEscape)
				inQuotes = !inQuotes;
			else if (!inQuotes)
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
			{
				assertm(!inQuotes, "%s: Exec::Parse() reached end of string while still inside quotes. some parts will be lost", cmd);
				break;
			}

			lastWasEscape = (*c == '\\');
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

	// check for "!dialog title" in first part
	RunWrapper runWrapper;
	static std::string dialogStr = "dialog";
	if (parts.size() && parts[0].mBang && !parts[0].mCmd.compare(0, dialogStr.length(), dialogStr))
	{
		const char* title = parts[0].mCmd.c_str() + dialogStr.length();
		assert(*title == ' ');
		title++;

		runWrapper.OpenDialog(title);

		parts.erase(parts.begin());
	}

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
			std::string stlcmd(cmd);

			if (mute && !runWrapper.HasDialog())
				stlcmd += " > /dev/null";

			bool cancelled = false;
			ret = runWrapper.ExecToStringArray(stlcmd.c_str(), output, cancelled);

			if (cancelled)
				break;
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
