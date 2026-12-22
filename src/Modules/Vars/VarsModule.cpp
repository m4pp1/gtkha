#include "Modules/Vars/VarsModule.h"
#include "Util/Config/ConfigFile.h"
#include "Util/ListenServer.h"
#include "Util/Exec.h"

REGISTER_MODULE_FACTORY(Vars, VarsModule, VarsModule);

constexpr bool VarsAssertOnUndefined = true;
VarsModule* VarsModule::mThis;

VarsModule::VarsModule(const InitParams& initParams)
	: Module(initParams)
{
	mThis = this;
	
	for(const ConfigFileKeyValue& keyValue : initParams.mModuleConfig.m_keys)
	{
		const char* key = keyValue.m_key.c_str();
		int value = atoi(keyValue.m_value.c_str());

		mVars.insert(std::pair(key, value));
	}

	Exec::RegisterBang("vars_flag_is_set", Static_Bang_Is_Set);
	Exec::RegisterBang("vars_flag_is_clr", Static_Bang_Is_Clr);
	Exec::RegisterBang("vars_flag_set", Static_Bang_Set);
	Exec::RegisterBang("vars_flag_clr", Static_Bang_Clr);
}

VarsModule::~VarsModule()
{
	mThis = nullptr;
}

VarsModule::TMap::iterator VarsModule::Get(const char* key)
{
	for(TMap::iterator iter = mVars.begin(); iter != mVars.end(); ++iter)
		if (iter->first == key)
			return iter;

	if (VarsAssertOnUndefined)
		assertm(false, "%s: attempt to read undefined var\n", key);

	return mVars.end();
}

int VarsModule::Bang_IsSet(const char* args, Exec::TStringArray* outStrings, bool flip)
{
	std::lock_guard<std::mutex> lock(mMutex);

	TMap::iterator iter = Get(args);
	if (iter != mVars.end())
	{
		bool is_set = iter->second != 0;
		if (flip)
			is_set != flip;
		return is_set ? 0 : 1;
	}
	
	// not found
	return 1;
}

int VarsModule::Static_Bang_Is_Set(const char* args, Exec::TStringArray* outStrings)
{
	return mThis->Bang_IsSet(args, outStrings, false);
}

int VarsModule::Static_Bang_Is_Clr(const char* args, Exec::TStringArray* outStrings)
{
	return mThis->Bang_IsSet(args, outStrings, true);
}

int VarsModule::Static_Bang_Set(const char* args, Exec::TStringArray* outStrings)
{
	std::lock_guard<std::mutex> lock(mThis->mMutex);

	TMap::iterator iter = mThis->Get(args);
	if (iter != mThis->mVars.end())
		iter->second = 1;

	return 0;
}

int VarsModule::Static_Bang_Clr(const char* args, Exec::TStringArray* outStrings)
{
	std::lock_guard<std::mutex> lock(mThis->mMutex);

	TMap::iterator iter = mThis->Get(args);
	if (iter != mThis->mVars.end())
		iter->second = 0;

	return 0;
}
