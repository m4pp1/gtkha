#pragma once
#include "common.h"
#include "Modules/Module.h"

class InputModule : public Module
{
public:
	InputModule(const InitParams& initParams);

	virtual bool KeyPressed(const KeyEvent& keyEvent) override;

private:
	struct Input
	{
		unsigned char mKeyVal;
		std::string mEvent;
	};
	std::vector<Input> mInputs;
};
