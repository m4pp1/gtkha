#include "Util/Exec.h"
#include "Util/Log.h"
#include "Util/HistoryBuffer.h"
#include "Util/POpenWrapper.h"
#include "UI/UIMain.h"
#include <atomic>
#include <algorithm>

// private
namespace Exec
{
	typedef std::map<std::string, Bang> TMap;
	constexpr bool Noisy = false;

	TMap m_bangs;

	UIMain*         g_uiMain;
	std::atomic_int g_runContext;

	void Init(UIMain* uiMain)
	{
		g_uiMain = uiMain;
	}

	// standalone class to remove buffer management from an already complicated function
	class ExpandingBuffer
	{
	public:
		ExpandingBuffer()
			: mBufferSize(DefaultSize)
			, mBuffer((char*)malloc(mBufferSize))
			, mNumRead(0)
		{
			assert(mBuffer);
		}

		~ExpandingBuffer()
		{
			free(mBuffer); // note: we free the buffer, use it before we are called
		}

		void Add(const char* bytes, const size_t bytesSize)
		{
			if (mNumRead + bytesSize > mBufferSize)
			{
				mBufferSize = std::max(mBufferSize * (size_t)2, mBufferSize + bytesSize);
				mBuffer = (char*)realloc(mBuffer, mBufferSize);
				assert(mBuffer);
			}
			memcpy(mBuffer + mNumRead, bytes, bytesSize);
			mNumRead += bytesSize;
		}

		char* GetBuffer(size_t& outSize) const
		{
			outSize = mNumRead;
			return mBuffer;
		}

	private:
		static constexpr size_t DefaultSize = 8192;

		size_t mBufferSize;
		char* mBuffer;
		size_t mNumRead;
	};

	// note: this also strips '\n's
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
			mDialog = g_uiMain->CreateModalDialog(setup);
		}

		bool HasDialog() const { return mDialog != nullptr; }

		int ExecToStringArray(const char* cmd, TStringArray* outLines, bool& outCancelled)
		{
			int ret = -1;
			bool log = (mDialog != nullptr) || false;

			if (log)
				printf("exec-%d: running %s\n", mRunContext, cmd);

			// note: elsewhere PYTHONUNBUFFERED is setenv()d
			if (POpenWrapper* openWrapper = POpenWrapper::Open(cmd))
			{
				ExpandingBuffer buffer;

				while(true)
				{
					std::string strBuf;
					//if (log)
					//	printf("break\n");
					bool ok = openWrapper->Read(strBuf);
					
					const char* buf = strBuf.c_str();
					if (ok)
					{
						if (strlen(buf))
						{
							if (log)
								printf("exec-%d: got {%s}\n", mRunContext, buf);
							if (mDialog)
							{
								mHistory.Add(buf);
								g_uiMain->SetDialogLabel(mDialog, mHistory.GetAll().c_str());
							}
							if (outLines)
								buffer.Add(buf, strlen(buf));
						}
					}
					else
					{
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
				
				if (outLines)
				{
					size_t size;
					const char* bytes = buffer.GetBuffer(size);
					BufferToStringArray(bytes, size, *outLines);
				}

				ret = openWrapper->CloseAndGetReturnCode();
				delete openWrapper;
			}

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
	// tolerate multiple registrations, at least for now
	for(const std::pair<std::string, Bang>& pair : m_bangs)
		if (pair.first == name)
			assertm(false, "%s: already registered\n", name);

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
