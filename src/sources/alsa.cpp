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
// - multiple input loopback
//   - https://unix.stackexchange.com/questions/58484/what-is-the-alsamixer-of-pulse-audio
//     - install from apt and) use "pavucontrol" and look at the levels for both input devices
//   - https://unix.stackexchange.com/questions/573843/how-to-connect-audio-devices-to-loopback-devices-with-pulseaudio
//     - run "pactl list sources short" and look for sources with names starting "alsa-input"...
//     - pactl load-module module-loopback source=alsa_input.usb-C-Media_Electronics_Inc._USB_PnP_Sound_Device-00.multichannel-input # 58
//     - pactl load-module module-loopback source=alsa_input.usb-C-Media_Electronics_Inc._USB_PnP_Sound_Device-00.multichannel-input.2 # 60
//     - obviously add the latency fixes
// - you can load/unload these using a [toggle], remember "cmd1 && cmd2" syntax to run multiple
//
// https://chromium.googlesource.com/chromiumos/third_party/alsa-utils/+/8709ffe841e6f33094f7a547ee86591b29a40cf4/amixer/amixer.c
// https://www.alsa-project.org/alsa-doc/alsa-lib/group___h_control.html#ga13c9ad52c57ab7db06065a7f806b2369

#include "sources/alsa.h"
#include "util/ConfigFile.h"
#include <alsa/asoundlib.h>

const bool MixerDebug = false;

//
//
//

void AlsaDevice::GetState(UIState& uiState) const
{
  Device::GetState(uiState);
  
  uiState.mEnableButtonPressed = mEnabled;
  uiState.mValueButtonEnabled = true; // TODO: it's not a button :P
  uiState.mValue = mValue;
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

void AlsaDevice::UpdateStateFrom(const Device& srcDevice)
{
  Device::UpdateStateFrom(srcDevice);

  #ifdef LAZY_START
  const AlsaDevice& srcAlsaDevice = (const AlsaDevice&)srcDevice;
  mMin = srcAlsaDevice.mMin;
  mMax = srcAlsaDevice.mMax;
  mRange = srcAlsaDevice.mRange;
  mCardID = srcAlsaDevice.mCardID;
  mElemName = srcAlsaDevice.mElemName;
  mType = srcAlsaDevice.mType;
  #endif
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

  // neither of these names are great tbh
  // but at least
  // - mIniID should be ok for matching, if the devices switch hw:id
  // - mSourceID should be unique

  sprintf(fmtName, "%s-%s-%s", cardID, sname, typeName);
  device->mSourceID = fmtName;

  sprintf(fmtName, "%s-%s-%s", sname, name, typeName);
  device->mIniID = fmtName;

  device->mPrettyName = fmtName;
  device->mSource = this;

  device->mCardID = cardID;
  device->mElemName = sname;
  device->mType = type;

  device->mEnabled = (psw != 0);
  device->mMin = minVol;
  device->mMax = maxVol;
  device->mRange = maxVol - minVol;
  device->mValue = device->VolumeToUnit(curVol);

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

bool AlsaSource::QueueCallback(SourceMessage& message, WorkerData& workerData)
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
        float value = alsaDevice->UnitToVolume(message.mEventParam.f);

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
