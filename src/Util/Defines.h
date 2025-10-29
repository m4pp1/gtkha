#pragma once
#include "common.h"

#define REGISTER_DEFINE(x) static Defines::Init g##x##Init(#x, true);
#define REGISTER_DEFINE_CONDITIONAL(x, cond) static Defines::Init g##x##Init(#x, cond);

class Defines
{
public:
	struct Init
	{
		Init(const std::string& text, const bool enable) { Defines::Register(text, enable); }
	};

	static void Register(const std::string& name, const bool enable);
	static bool IfDef(const std::string& name);

private:
	std::vector<std::string> mRegistered;

	static Defines& GetSingleton();
	static Defines* gThis;
};
