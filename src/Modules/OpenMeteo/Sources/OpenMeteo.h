#pragma once
//#include "Device/Derived/Sources/Source.h"
//#include "Device/Derived/Sources/BasicDeviceUI.h"
//#include "Util/Curl.h"
#include "Loader/Layout/Node/UI/UILayoutNode.h"

namespace OpenMeteoIcons
{
	void Init();
	void Free();
};

struct Weather
{
	std::string mTime;
	bool  mIsDay;
	float mTemp;
	float mRainChance;
	int   mWMOCode;
	std::string mWeatherName;
};
struct WeatherArray
{
	bool HasData() const { return mWeather.size(); }
	void Worker_Refresh();

	std::vector<Weather> mWeather;
};

class OpenMeteoBaseUILayoutNode : public UILayoutNode
{
public:
	OpenMeteoBaseUILayoutNode();

protected:
	virtual void Worker_Refresh() override;

	WeatherArray mWeatherArray;
};

class OpenMeteoSimpleUILayoutNode : public OpenMeteoBaseUILayoutNode
{
public:
	virtual THash GetType() const override { return 'LOMS'; }
	virtual void Reflect(Reflectable::Data& data) const override {}

	OpenMeteoSimpleUILayoutNode() : OpenMeteoBaseUILayoutNode() {}

protected:
	virtual void InternalCreateControls(UIFactory* uiFactory) override;
	virtual void CopyPropertiesToUIControls() const override;

private:
	UILabel* mLabel;
};

class OpenMeteoLargeUILayoutNode : public OpenMeteoBaseUILayoutNode
{
public:
	virtual THash GetType() const override { return 'LOML'; }
	virtual void Reflect(Reflectable::Data& data) const override {}

	OpenMeteoLargeUILayoutNode();

protected:
	virtual void InternalCreateControls(UIFactory* uiFactory) override;
	virtual void CopyPropertiesToUIControls() const override;

private:
	static const size_t MaxBand = 8; // TODO: ideally this wouldn't just a magic number for the number i can fit on the display

	UIBoxContainer* mHorizontal;
	struct Band
	{
		UILabel* mTime;
		UIImage* mImage;
		UILabel* mState;

		UIBoxContainer* mVertical;

		UIFrame* mFrame;
	};
	mutable Band mBand[MaxBand];
};
