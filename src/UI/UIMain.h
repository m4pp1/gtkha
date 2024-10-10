#pragma once
#include "common.h"

struct UIControl;
class  UIFactory;

class UIMain
{
public:
	UIMain() {}
	virtual ~UIMain() {}

	typedef std::vector<UIControl*> TControlArray;

	virtual void ReadStateFromNative(TControlArray& Controls) = 0;
	virtual void WriteStateToNative(const TControlArray& Controls) = 0;
	virtual void ApplyLayout(TControlArray& Controls) = 0;
	virtual void PostAttach(TControlArray& Controls) = 0;

	virtual UIFactory* GetFactory() = 0;
};
