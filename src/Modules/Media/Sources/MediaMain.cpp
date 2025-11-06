#include "Modules/Media/Sources/MediaMain.h"
#include "Modules/Media/MediaModule.h"

//
//
//

MediaMainUILayoutNode::MediaMainUILayoutNode()
	: UILayoutNode()
	, mMedia(ModuleRegistry::Static_FindRef<MediaModule>())
{
	mIsTickable = true;
}

void MediaMainUILayoutNode::InternalCreateControls(UIFactory* uiFactory)
{
	mLabelPre  = uiFactory->CreateLabel();
	mLabelMain = uiFactory->CreateLabel(UILabel::EEllipsize::Start);
	mLabelPost = uiFactory->CreateLabel();

    mSeekBar  = uiFactory->CreateSlider(false);

    mButtonPrev = uiFactory->CreateButton(UIButton::EChildType::Icon, "media-skip-backward");
    mButtonPlay = uiFactory->CreateToggleButton(UIButton::EChildType::Icon, "media-playback-start");
    mButtonNext = uiFactory->CreateButton(UIButton::EChildType::Icon, "media-skip-forward");
    mButtonStop = uiFactory->CreateButton(UIButton::EChildType::Icon, "media-playback-stop");

    const int PrePostLabelWidth = 80;
    mLabelPre ->mSizeX.Set(PrePostLabelWidth);
    mLabelPost->mSizeX.Set(PrePostLabelWidth);

    const int ControlSize = 60;
    const int ControlGap = 5;
    UIControl* control[] = { mButtonPrev, mButtonPlay, mButtonNext, mButtonStop };
    for(int i = 0; i < sizeof(control) / sizeof(control[0]); ++i)
    {
        control[i]->mSizeX.Set(ControlSize);
        control[i]->mSizeY.Set(ControlSize);
    }

    // i suspect technically there's no longer any need to create layout as a deferred process, 
    // as the newer design means components are created on the fly.
    // we could probably just create our setup on the stack and pass it in directly.
    {
		UIBoxContainer::Setup vertical;

        {
			UIBoxContainer::Setup top;

            top.AddChild(mLabelPre , false, false, 5);
            top.AddChild(mLabelMain, true,  true,  5);
            top.AddChild(mLabelPost, false, false, 5);
            mTopRow = uiFactory->CreateBoxContainer(EOrientation::Horizontal, &top);
        }

        {
			UIBoxContainer::Setup bot(ControlGap);
            bot.AddChild(mSeekBar   , true,  true,  5);
            bot.AddChild(mButtonPrev, false, false, 0);
            bot.AddChild(mButtonPlay, false, false, 0);
            bot.AddChild(mButtonNext, false, false, 0);
            bot.AddChild(mButtonStop, false, false, 5);
            mBotRow = uiFactory->CreateBoxContainer(EOrientation::Horizontal, &bot);
        }

        vertical.AddChild(mTopRow);
        vertical.AddChild(mBotRow);
        mVertical = uiFactory->CreateBoxContainer(EOrientation::Vertical, &vertical);
    }

	mPackingForParent.mFill = true;
	mVertical->mParentFill = true;
}

void MediaMainUILayoutNode::ManuallyCopyNonPropertyDataToUIControls()
{
	const MediaPlayerModule::State& state = mMedia.GetPlayer().GetState();

	mSeekBar->mEnabled = false;
	mSeekBar->mStep.Set(0.05f);

	mButtonPrev->mEnabled = mButtonPlay->mEnabled = mButtonNext->mEnabled = false;

	if (state.mValid)
	{
		mVertical->mEnabled = mTopRow->mEnabled = mBotRow->mEnabled = true;

		{
			{
				mButtonPrev->mEnabled = mButtonPlay->mEnabled = mButtonNext->mEnabled = true;
				mButtonPlay->mPressed.Set(state.mIsPlaying);

				int curr_track = state.mTrackCur;
				int num_tracks = state.mTrackMax;

				unsigned curr = state.mTimeSecsCur;
				unsigned leng = state.mTimeSecsMax;
				float progress = state.mProgress;
				mSeekBar->mValue.Set(progress);
				mSeekBar->mEnabled = true;

				char text[256];
				sprintf(text, "%02d/%02d %dm%02ds", 
					curr_track >=0 ? (curr_track + 1) : curr_track, num_tracks,
					curr / 60, curr % 60);
				mLabelPre->mLabel.Set(text);

				unsigned negativecurr = leng - curr;
				sprintf(text, "-%dm%02ds", negativecurr / 60, negativecurr % 60);
				mLabelPost->mLabel.Set(text);
			}

			mLabelMain->mLabel.Set(state.mDetail);
		}
	}
}

void MediaMainUILayoutNode::UIEvent(UIControl* control, UINodeMessage& message)
{
    if (control == mSeekBar)
        mMedia.GetPlayer().Seek(mSeekBar->mValue.Get());
    else if (control == mButtonPrev)
		mMedia.GetPlayer().Prev();
    else if (control == mButtonPlay)
		mMedia.GetPlayer().TogglePause(); // TODO: probably should be more similar to MediaVolumeDeviceUI::UIControlStateChangedUpdateDevice()
    else if (control == mButtonNext)
		mMedia.GetPlayer().Next();
	else if (control == mButtonStop)
		mMedia.GetPlayer().Stop();

	#if 0 // MediaChooserUILayoutNode::UIEvent() did the below to update state, however for us it will trash seeks with the stale data in the player state
	CopyPropertiesToUIControls();
	#endif

	// don't call Worker_HandleMessage()
    message.mChangedControl = nullptr;
}
