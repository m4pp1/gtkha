// commands
// - speaker-test # makes 'noise'
// - pulseaudio --help
// - alsamixer # ui: f6 to set device, then cursors, click to toggle mutes
//   - turned Automatic Gain Control off there, idk how much it helps
// - amixer
// 	 - amixer controls -c[0|1|2]
//   - amixer -c 2 sset Mic toggle # toggle mic on card 2
//   - simple controls are definitely the way
// - loopback
//   - useful for line in -> another bluetooth device
//   - pactl load-module module-loopback latency_msec=1
//   - pactl unload-module module-loopback
//   - https://gitlab.freedesktop.org/pulseaudio/pulseaudio/-/issues/1365
//     says default is 200ms

#include "sources/alsa.h"
#include <alsa/asoundlib.h>
#include "ConfigFile.h"

const bool MixerDebug = false;

//
//
//

void AlsaDevice::GetState(UIState& uiState) const
{
  uiState.mEnableButtonPressed = mEnabled;
  uiState.mValueButtonEnabled = true; // TODO: it's not a button :P
  uiState.mValue = mValue;

	uiState.mMin = mMin;
	uiState.mMax = mMax;
	uiState.mStep = (mMax - mMin) / 100.0f;
}

void AlsaDevice::EnabledClicked(UIState& uiState)
{
  bool enabled = uiState.mEnableButtonPressed;

  SourceMessage* event = new SourceMessage;
  event->mSource = mSource;
  event->mDevice = this;
  event->mEventType = (int)AlsaSource::EventType::SetEnabled;
	event->mEventParam.b = enabled;
  Worker::QueueMessage(event);

  mEnabled = enabled;
}

void AlsaDevice::ValueChanged(UIState& uiState)
{
  float value = uiState.mValue;

  SourceMessage* event = new SourceMessage; // TODO: consistently use message instead of event
  event->mSource = mSource;
  event->mDevice = this;
  event->mEventType = (int)AlsaSource::EventType::SetVolume;
  event->mEventParam.f = value;
  Worker::QueueMessage(event);

  mValue = value;
}

//
//
//

AlsaSource::AlsaSource(const ConfigFile& config, Curl& curl, JsonBuf& jsonBuf)
  : Source(config, curl, jsonBuf, "alsa")
{
  if (const ConfigFile::Section* section = config.GetSection(mSectionName))
  {
  }
}

void AlsaSource::Populate(JsonBuf& jsonBuf, std::vector<Device*>& devices)
{
  int totalCards = 0;
  int card = -1;
  while(true)
  {
    int err = snd_card_next(&card);
    if (err < 0)
      break;
    if (card < 0)
      break;
    ++totalCards;
  }

  int uid = 4096; // TODO: this is not a good way to stop ids colliding between sources

  PopulateCard("default", uid, devices);

  for(int card = 0; card < totalCards; ++card)
  {
    char cardID[64];
    sprintf(cardID, "hw:%d", card);

    PopulateCard(cardID, uid, devices);
  }
}

void AlsaSource::PopulateCard(const char* cardID, int& uid, std::vector<Device*>& devices)
{
  // open ctl
  const char* failFunc = nullptr;
  int err;

  snd_ctl_t* handle;
	if ((err = snd_ctl_open(&handle, cardID, 0)) < 0)
		failFunc = "snd_ctl_open";
	else
	{
		// get info
		snd_ctl_card_info_t* info;
		snd_ctl_card_info_alloca(&info);
		if ((err = snd_ctl_card_info(handle, info)) < 0)
			failFunc = "snd_ctl_card_info";
		else
		{
			const char* cardAnotherID = snd_ctl_card_info_get_id(info);
      const char* cardName = snd_ctl_card_info_get_name(info);
			const char* cardLongName = snd_ctl_card_info_get_longname(info);
			
      if (MixerDebug)
        printf("mixer: found card %s anotherId=%s name=%s longName(%s)\n", 
          cardID, cardAnotherID, cardName, cardLongName);

			// get handle
		  snd_mixer_t* mhandle;
		  if ((err = snd_mixer_open(&mhandle, 0)) < 0)
		  	failFunc = "snd_mixer_open";
		  else
		  {
		  	//printf("open ok\n");

	  		if ((err = snd_mixer_attach(mhandle, cardID)) < 0)
	  			failFunc = "snd_mixer_attach";
	  		else
	  		{
	  			if ((err = snd_mixer_selem_register(mhandle, nullptr, nullptr)) < 0)
		  			failFunc = "snd_mixer_selem_register";
		  		else
	  			{
				  	// load
				    if ((err = snd_mixer_load(mhandle)) < 0)
				    	failFunc = "snd_mixer_load";
				    else
						{
							//printf("load ok\n");

							snd_mixer_selem_id_t* sid;
							snd_mixer_selem_id_alloca(&sid);

							// iterate elements
							for (snd_mixer_elem_t* elem = snd_mixer_first_elem(mhandle); elem; elem = snd_mixer_elem_next(elem))
							{
								snd_mixer_selem_get_id(elem, sid);

								const char* sname = snd_mixer_selem_id_get_name(sid);
								const int id = snd_mixer_selem_id_get_index(sid); // not unique

								// only interested in playback
								// mics also have a playback (their 'record' is 'capture' which i don't care about)
                {
                  bool hasVolume = snd_mixer_selem_has_playback_volume(elem);
                  bool hasSwitch = snd_mixer_selem_has_playback_switch(elem);
                  if (MixerDebug)
                    printf(" mixer: found element PLAYBACK %d(%s) hasVolume:%d hasSwitch:%d\n", id, sname, hasVolume, hasSwitch);
                  if (hasVolume && hasSwitch)
                  {
                    AddDevice(cardID, cardLongName, sname, elem, AlsaDevice::Type::Playback, uid, devices);
                  }
                }

                {
                  bool hasVolume = snd_mixer_selem_has_capture_volume(elem);
                  bool hasSwitch = snd_mixer_selem_has_capture_switch(elem);
                  if (MixerDebug)
                    printf(" mixer: found element CAPTURE  %d(%s) hasVolume:%d hasSwitch:%d\n", id, sname, hasVolume, hasSwitch);
                  if (hasVolume && hasSwitch)
                  {
                    AddDevice(cardID, cardLongName, sname, elem, AlsaDevice::Type::Capture, uid, devices);
                  }
                }
							}

              snd_mixer_free(mhandle); // snd_mixer_load()
						}

            // snd_mixer_register()
					}

          snd_mixer_detach(mhandle, cardID); // snd_mixer_attach()
				}

				snd_mixer_close(mhandle); // snd_mixer_open()
			}
		}

    snd_ctl_close(handle); // snd_ctl_open()
	}

	if (err)
		printf("fail in %s with %d(%s)\n", failFunc, err, snd_strerror(err));
}

void AlsaSource::AddDevice(
  const char* cardID, const char* name, const char* sname, snd_mixer_elem_t* elem,
  AlsaDevice::Type type,
  int& uid, std::vector<Device*>& devices)
{
  AlsaDevice* device = new AlsaDevice;

  // we fetch as mono, as we aren't interested in dealing with separate channels
  const char* typeName = nullptr;
  long minVol, maxVol, curVol;
  int psw;

  switch(type)
  {
  case AlsaDevice::Type::Playback:
    typeName = "playback";
    snd_mixer_selem_get_playback_volume_range(elem, &minVol, &maxVol);
    snd_mixer_selem_get_playback_volume(elem, SND_MIXER_SCHN_MONO, &curVol);
    snd_mixer_selem_get_playback_switch(elem, SND_MIXER_SCHN_MONO, &psw);
    break;
  case AlsaDevice::Type::Capture:
    typeName = "capture";
    snd_mixer_selem_get_capture_volume_range(elem, &minVol, &maxVol);
    snd_mixer_selem_get_capture_volume(elem, SND_MIXER_SCHN_MONO, &curVol);
    snd_mixer_selem_get_capture_switch(elem, SND_MIXER_SCHN_MONO, &psw);
    break;
  }

  char fmtName[256];

  device->mIDInt = uid++;

  // likely this is the most useful name, though may not be consistent
  sprintf(fmtName, "%s-%s-%s", cardID, sname, typeName);
  device->mIDStr = fmtName;

  sprintf(fmtName, "%s-%s-%s", sname, name, typeName);
  device->mName = fmtName;
  device->mSource = this;

  device->mCardID = cardID;
  device->mElemName = sname;
  device->mType = type;

  device->mEnabled = (psw != 0);
  device->mValue = (float)curVol;
  device->mMin = minVol;
  device->mMax = maxVol;

  devices.push_back(device);

}

struct MixerHelper
{
	MixerHelper(const char* cardID, const char* elemName)
    : mCardID(cardID)
    , mElemName(elemName)
	{
		// open handle in mode 0 (ret 0 == success)
		if (snd_mixer_open(&mHandle, 0) == 0)
		{
			// select card
			snd_mixer_attach(mHandle, mCardID);
			snd_mixer_selem_register(mHandle, NULL, NULL);
			snd_mixer_load(mHandle);

			// setup for element lookup
			snd_mixer_selem_id_t* info;
			snd_mixer_selem_id_malloc(&info);
	    snd_mixer_selem_id_set_index(info, 0);
	    snd_mixer_selem_id_set_name(info, mElemName);

	    // get element
	    mElem = snd_mixer_find_selem(mHandle, info);
	  }
	}
	~MixerHelper()
	{
    // cleanup
    snd_mixer_free(mHandle); // snd_mixer_load()
    // snd_mixer_selem_register()
    snd_mixer_detach(mHandle, mCardID); // snd_mixer_attach()

		snd_mixer_close(mHandle);
	}

  const char* mCardID;
  const char* mElemName;
	snd_mixer_t* mHandle = nullptr;
	snd_mixer_elem_t* mElem = nullptr;
};

bool AlsaSource::QueueCallback(SourceMessage& message, JsonBuf& jsonBuf)
{
	AlsaDevice* alsaDevice = (AlsaDevice*)message.mDevice;

  int deviceID = alsaDevice->mIDInt;
  const char* cardID = alsaDevice->mCardID.c_str();
  const char* elemName = alsaDevice->mElemName.c_str();

	MixerHelper help(cardID, elemName);
	if (help.mElem)
	{
	  switch((EventType)message.mEventType)
	  {
		case EventType::SetEnabled:
			{
				bool enabled = message.mEventParam.b;
        //printf("AlsaSource: set %d (%s/%s) enabled %d\n", deviceID, cardID, elemName, enabled);
        switch(alsaDevice->mType)
        {
        case AlsaDevice::Type::Playback:
          snd_mixer_selem_set_playback_switch_all(help.mElem, enabled ? 1 : 0);
          break;
        case AlsaDevice::Type::Capture:
          snd_mixer_selem_set_capture_switch_all(help.mElem, enabled ? 1 : 0);
          break;
        }
			}
			break;

		case EventType::SetVolume:
      {
        float value = message.mEventParam.f;
        //printf("AlsaSource: set %d (%s/%s) value %.02f\n", deviceID, cardID, elemName, value);
        switch(alsaDevice->mType)
        {
        case AlsaDevice::Type::Playback:
          snd_mixer_selem_set_playback_volume_all(help.mElem, (long)value);
          break;
        case AlsaDevice::Type::Capture:
          snd_mixer_selem_set_capture_volume_all(help.mElem, (long)value);
          break;
  			}
      }
			break;
	  }
	}

  return true;
}

#if 0
//
// https://chromium.googlesource.com/chromiumos/third_party/alsa-utils/+/8709ffe841e6f33094f7a547ee86591b29a40cf4/amixer/amixer.c
// https://www.alsa-project.org/alsa-doc/alsa-lib/group___h_control.html#ga13c9ad52c57ab7db06065a7f806b2369
//

static int smixer_level = 0;
static struct snd_mixer_selem_regopt smixer_options;

static void error(const char *fmt,...)
{
  va_list va;
  va_start(va, fmt);
  fprintf(stderr, "amixer: ");
  vfprintf(stderr, fmt, va);
  fprintf(stderr, "\n");
  va_end(va);
}

int AlsaTestCard(const char* card)
{
  int err;

  // get 'handle' from 'card'

  snd_ctl_t *handle;
  if ((err = snd_ctl_open(&handle, card, 0)) < 0) {
    error("Control device %s open error: %s", card, snd_strerror(err));
    return err;
  }
  
  // get 'info' from 'handle'
  snd_ctl_card_info_t *info;
  snd_ctl_card_info_alloca(&info);
  if ((err = snd_ctl_card_info(handle, info)) < 0) {
    error("Control device %s hw info error: %s", card, snd_strerror(err));
    return err;
  }

  printf("Card %s '%s'/'%s'\n", card, snd_ctl_card_info_get_id(info),
         snd_ctl_card_info_get_longname(info));
  printf("  Mixer name  : '%s'\n", snd_ctl_card_info_get_mixername(info));
  printf("  Components  : '%s'\n", snd_ctl_card_info_get_components(info)); // empty

  // get control list
  snd_ctl_elem_list_t *clist;
  snd_ctl_elem_list_alloca(&clist);
  if ((err = snd_ctl_elem_list(handle, clist)) < 0) {
    error("snd_ctl_elem_list failure: %s", snd_strerror(err));
  } else {
    printf("  Controls      : %i\n", snd_ctl_elem_list_get_count(clist));
  }
  snd_ctl_close(handle);

  // get handle for mixer 0
  snd_mixer_t *mhandle;
  if ((err = snd_mixer_open(&mhandle, 0)) < 0) {
    error("Mixer open error: %s", snd_strerror(err));
    return err;
  }

  // attach?
  if (smixer_level == 0 && (err = snd_mixer_attach(mhandle, card)) < 0) {
    error("Mixer attach %s error: %s", card, snd_strerror(err));
    snd_mixer_close(mhandle);
    return err;
  }

  // note: condition based on smixer_level
  // mixer register (selem= simple elements)
  if ((err = snd_mixer_selem_register(mhandle, smixer_level > 0 ? &smixer_options : NULL, NULL)) < 0) {
    error("Mixer register error: %s", snd_strerror(err));
    snd_mixer_close(mhandle);
    return err;
  }

  // load mixer
  err = snd_mixer_load(mhandle);
  if (err < 0) {
    error("Mixer load %s error: %s", card, snd_strerror(err));
    snd_mixer_close(mhandle);
    return err;
  }
  printf("  Simple ctrls  : %i\n", snd_mixer_get_count(mhandle));

  // dump simple elements
  // static int selems(int level)
  snd_mixer_selem_id_t* sid;
  snd_mixer_selem_id_alloca(&sid);
  for (snd_mixer_elem_t* elem = snd_mixer_first_elem(mhandle); elem; elem = snd_mixer_elem_next(elem))
  {
    snd_mixer_selem_get_id(elem, sid);

    printf("-- Simple mixer control '%s',%i (active=%d)\n", 
      snd_mixer_selem_id_get_name(sid), 
      snd_mixer_selem_id_get_index(sid),
      snd_mixer_selem_is_active(elem));

    // show_selem(handle, sid, "  ", level);
    bool hasCommonVolume = snd_mixer_selem_has_common_volume(elem); // alt to separate playback and capture
    bool hasPlaybackVolume = snd_mixer_selem_has_playback_volume(elem);
    bool hasCaptureVolume = snd_mixer_selem_has_capture_volume(elem);
    printf("--- volume: common:%d playback:%d capture:%d\n", 
      hasCommonVolume, hasPlaybackVolume, hasCaptureVolume);

    bool hasCommonSwitch = snd_mixer_selem_has_common_switch(elem); // playback and capture joined
    bool hasPlaybackSwitch = snd_mixer_selem_has_playback_switch(elem);
    bool hasCaptureSwitch = snd_mixer_selem_has_capture_switch(elem);
    printf("--- switch: common:%d playback:%d capture:%d\n", 
      hasCommonSwitch, hasPlaybackSwitch, hasCaptureSwitch);

    // no output
    if (snd_mixer_selem_is_enumerated(elem))
    {
      char itemname[40];

      int items = snd_mixer_selem_get_enum_items(elem);
      printf("  Items:");
      for (int i = 0; i < items; i++)
      {
        snd_mixer_selem_get_enum_item_name(elem, i, sizeof(itemname) - 1, itemname);
        printf(" '%s'", itemname);
      }
      printf("\n");

      unsigned int idx;
      for (int i = 0; !snd_mixer_selem_get_enum_item(elem, (snd_mixer_selem_channel_id_t)i, &idx); i++)
      {
        snd_mixer_selem_get_enum_item_name(elem, idx, sizeof(itemname) - 1, itemname);
        printf("  Item%d: '%s'\n", i, itemname);
      }
    }

    // in a suprising twist; "Mic" has 
    // a playback volume (the mic input) # appears as "mic"     in alsamixer, 127 levels
    // a capture volume (something else) # appears as "capture" in alsamixer, 16 levels
    // so i'm only interested in things with a playback channel (and a switch)
    // there's no obvious description of whether something is an input or output in simple controls
    // but i guess that doesn't matter for my purposes
    if (hasPlaybackVolume)
    {
      long pmin = 0, pmax = 0;
      long pvol;

      snd_mixer_selem_get_playback_volume_range(elem, &pmin, &pmax);
      snd_mixer_selem_get_playback_volume(elem, SND_MIXER_SCHN_MONO, &pvol); // or, channel 0..SND_MIXER_SCHN_LAST if snd_mixer_selem_has_playback_channel(chn)
      printf("--- volume range %d..%d = %d\n", pmin, pmax, pvol);
    }

    if (hasPlaybackSwitch)
    {
      int psw;
      snd_mixer_selem_get_playback_switch(elem, SND_MIXER_SCHN_MONO, &psw);
      printf("--- volume switch %d\n", psw);;
    }

    if (hasCaptureVolume)
    {
      long cmin = 0, cmax = 0;
      long cvol;
      snd_mixer_selem_get_capture_volume_range(elem, &cmin, &cmax);
      snd_mixer_selem_get_capture_volume(elem, SND_MIXER_SCHN_MONO, &cvol);
      printf("--- capture range %d..%d = %d\n", cmin, cmax, cvol);
    }

    if (hasCaptureSwitch)
    {
      int csw;
      snd_mixer_selem_get_capture_switch(elem, SND_MIXER_SCHN_MONO, &csw);
      printf("--- capture switch %d\n", csw);
    }
  }

  // close mixer
  snd_mixer_close(mhandle);
  return 0;
}

int AlsaTest()
{
#if 0
  AlsaTestCard("default");
#else  
  // https://gist.github.com/dontknowmyname/4536535
  int totalCards = 0;
  int card = -1;
  while(true)
  {
    int err = snd_card_next(&card);
    if (err < 0)
      break;
    if (card < 0)
      break;
    ++totalCards;
  }
  printf("%d cards\n");

  for(int card = 0; card < totalCards; ++card)
  {
    char str[64];
    sprintf(str, "hw:%d", card);
    AlsaTestCard(str);
  }
#endif

  return 0;
}
#endif

