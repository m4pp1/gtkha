#include "common.h"
#include "Layout/Node/UI/UILayoutNode.h"

class TimerModule;
class POpenWrapper;

class TimerUILayoutNode : public UILayoutNode
{
public:
	TimerUILayoutNode();
	~TimerUILayoutNode();

	void SetModule(TimerModule* module)
	{
		mModule = module;
	}

	virtual THash GetType() const override { return 'LTIM'; }
	virtual void Reflect(Reflectable::TypeInfo& data) const override {}

protected:
	virtual void InternalCreateControls(UIFactory* uiFactory) override;
	virtual void UIEvent(UIControl* control, UINodeMessage& outMessage) override;

	virtual void Main_Tick(float dt) override;

private:
	void DisableScreenSaver(bool disable);

	TimerModule* mModule = nullptr;
	POpenWrapper* mAlarm = nullptr;

	enum class Mode
	{
		Set,
		Run,
	};

	void SetMode(Mode nextMode);
	void SetEnabled();
	void SetText();

	void StartAlarm(bool repeating);
	void StopAlarm();

	UILabel*  mActionLabel;

	struct SetUI
	{
		UIBoxContainer* mFrame;
		UILabel*  mTime;

		UIButton* mReset;
		UIButton* mPlus1;
		UIButton* mPlus5;
		UIButton* mPlus10;
	} mSet;

	struct RunUI
	{
		UIBoxContainer* mFrame;

		UIProgressBar* mProgress;
	} mRun;

	UIButton* mButton;
	float mSecondsFloat;
	int mSeconds;
	int mSaveSeconds;
	bool mFlash;

	Mode mMode;
	bool mDisabledScreenSaver = false;
	bool mDucked = false;
};
