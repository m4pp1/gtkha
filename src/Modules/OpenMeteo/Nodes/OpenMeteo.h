#pragma once
#include "Layout/Node/UI/UILayoutNode.h"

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
	void Worker_Refresh(std::recursive_mutex& mutex);

	std::vector<Weather> mWeather;
};

class OpenMeteoBaseUILayoutNode : public UILayoutNode
{
public:
	OpenMeteoBaseUILayoutNode();

protected:
	virtual void Worker_InternalRefresh() override;

	WeatherArray mWeatherArray;
};

class OpenMeteoSimpleUILayoutNode : public OpenMeteoBaseUILayoutNode
{
public:
	virtual THash GetType() const override { return 'LOMS'; }
	virtual void Reflect(Reflectable::TypeInfo& data) const override {}

	OpenMeteoSimpleUILayoutNode() : OpenMeteoBaseUILayoutNode() {}

protected:
	virtual void InternalCreateControls(UIFactory* uiFactory) override;
	virtual void ManuallyCopyNonPropertyDataToUIControls() override;

private:
	UILabel* mLabel;
};

class OpenMeteoLargeUILayoutNode : public OpenMeteoBaseUILayoutNode
{
public:
	virtual THash GetType() const override { return 'LOML'; }
	virtual void Reflect(Reflectable::TypeInfo& data) const override {}

	OpenMeteoLargeUILayoutNode();

protected:
	virtual void InternalCreateControls(UIFactory* uiFactory) override;
	virtual void ManuallyCopyNonPropertyDataToUIControls() override;

private:
	static const size_t MaxBand = 8; // TODO: ideally this wouldn't just a magic number for the number i can fit on the display

	UIBoxContainer* mHorizontal;
	struct Band
	{
		UILabel* mTime;
		UIImage* mImage;
		UILabel* mState;

		UIBoxContainer* mVertical;

		UIFrameContainer* mFrame;
	};
	mutable Band mBand[MaxBand];
};
