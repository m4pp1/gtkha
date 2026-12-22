#pragma once
#include "common.h"
#include "Modules/Module.h"
#include "Util/Exec.h"
#include <mutex>

class VarsModule : public Module
{
public:
	VarsModule(const InitParams& initParams);
	~VarsModule();

private:
	typedef std::map<std::string, int> TMap;

	TMap::iterator Get(const char* key);

	static int Static_Bang_Is_Set(const char* args, Exec::TStringArray* outStrings);
	static int Static_Bang_Is_Clr(const char* args, Exec::TStringArray* outStrings);
	static int Static_Bang_Set(const char* args, Exec::TStringArray* outStrings);
	static int Static_Bang_Clr(const char* args, Exec::TStringArray* outStrings);

	int Bang_IsSet(const char* args, Exec::TStringArray* outStrings, bool flip);

private:
	static VarsModule* mThis;

	std::mutex mMutex;
	std::map<std::string, int> mVars;
};
