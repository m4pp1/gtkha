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
//     - you can load/unload these using a [toggle], remember "cmd1 && cmd2" syntax to run multiple
// - streaming audio from windows
//   - scream windows server: https://github.com/duncanthrax/scream
//     link includes setup, registry key required to install it and latency clues
//   - test
//     - client: ./scream -o alsa -t 100 # low latency, write to alsa
//   - as service
//     - https://unix.stackexchange.com/questions/192706/how-could-we-allow-non-root-users-to-control-a-systemd-service
//     - /etc/systemd/system/scream.service
//     - use with same commandline as above
//
// https://chromium.googlesource.com/chromiumos/third_party/alsa-utils/+/8709ffe841e6f33094f7a547ee86591b29a40cf4/amixer/amixer.c
// https://www.alsa-project.org/alsa-doc/alsa-lib/group___h_control.html#ga13c9ad52c57ab7db06065a7f806b2369

#include "Device/Sources/Alsa/Alsa.h"
#include "Device/DeviceMessage.h"
#include "Device/UIState.h"
#include "Util/ConfigFile.h"
#include <alsa/asoundlib.h>

const bool MixerDebug = false;

//
//
//

void AlsaDevice::GetUIState(UIState& uiState) const
{
	BasicDevice::GetUIState(uiState);

	// read properties
	bool deviceEnabled = Property(EPropID::Enabled).GetBool();
	float value = Property(EPropID::Value).GetFloat();

	// update ui
    UIToggleButton& uiButton = GetUIEnabledButton(uiState);
    UISlider& uiSlider = GetUIValueSlider(uiState);

	uiButton.mPressed = deviceEnabled;
	uiSlider.mEnabled = true;
	uiSlider.mVisible = true;
	uiSlider.mValue = value;
}

// generic implementation
void AlsaDevice::UIStateChanged(int propID, UIState& uiState, DeviceMessage& message)
{
	EPropID basicPropID = (EPropID)propID;

	switch(basicPropID)
	{
	case EPropID::Enabled:
		{
			// read ui
			bool pressed = uiState.ToggleButton(propID).mPressed;

			// update other ui elements

			// update device property
			Property(basicPropID).SetBool(pressed);
		}
		break;

	case EPropID::Value:
		{
			// read ui
			float value = uiState.Slider(propID).mValue;

			// update other ui elements

			// update device property
			Property(basicPropID).SetFloat(value);
		}
		break;
	}
}

//
//
//

AlsaSource::AlsaSource(const ConfigFile& config)
	: Source(config, "alsa")
	, mDefs(BasicDevice::gDefs)
{
	mDefs.resize(AlsaDevice::Prop_Num);
	mDefs[AlsaDevice::Prop_Min]      = DevicePropertyDef("min",      DevicePropertyDef::EType::Float);
	mDefs[AlsaDevice::Prop_Max]      = DevicePropertyDef("max",      DevicePropertyDef::EType::Float);
	mDefs[AlsaDevice::Prop_CardID]   = DevicePropertyDef("cardID",   DevicePropertyDef::EType::String);
	mDefs[AlsaDevice::Prop_ElemName] = DevicePropertyDef("elemName", DevicePropertyDef::EType::String);
	mDefs[AlsaDevice::Prop_Type]     = DevicePropertyDef("type",     DevicePropertyDef::EType::Enum);

	if (const ConfigFile::Section* section = config.GetSection(mSectionName))
	{
	}
}

void AlsaSource::Worker_Populate(WorkerData& workerData, std::vector<Device*>& devices)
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

	Worker_PopulateCard("default", uid, devices);

	for(int card = 0; card < totalCards; ++card)
	{
		char cardID[64];
		sprintf(cardID, "hw:%d", card);

		Worker_PopulateCard(cardID, uid, devices);
	}
}

void AlsaSource::Worker_PopulateCard(const char* cardID, int& uid, std::vector<Device*>& devices)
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
										Worker_AddDevice(cardID, cardLongName, sname, elem, AlsaDevice::Type::Playback, uid, devices);
									}
								}

								{
									bool hasVolume = snd_mixer_selem_has_capture_volume(elem);
									bool hasSwitch = snd_mixer_selem_has_capture_switch(elem);
									if (MixerDebug)
										printf(" mixer: found element CAPTURE  %d(%s) hasVolume:%d hasSwitch:%d\n", id, sname, hasVolume, hasSwitch);
									if (hasVolume && hasSwitch)
									{
										Worker_AddDevice(cardID, cardLongName, sname, elem, AlsaDevice::Type::Capture, uid, devices);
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

void AlsaSource::Worker_AddDevice(
	const char* cardID, const char* name, const char* sname, snd_mixer_elem_t* elem,
	AlsaDevice::Type type,
	int& uid, std::vector<Device*>& devices)
{
	AlsaDevice* device = (AlsaDevice*)CreateDevice();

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

	device->mPropertyData[AlsaDevice::Prop_CardID].SetString(cardID);
	device->mPropertyData[AlsaDevice::Prop_ElemName].SetString(sname);
	device->mPropertyData[AlsaDevice::Prop_Type].SetEnum<AlsaDevice::Type>(type);

	device->Property(BasicDevice::EPropID::Enabled).SetBool(psw != 0);
	device->mPropertyData[AlsaDevice::Prop_Min].SetFloat(minVol);
	device->mPropertyData[AlsaDevice::Prop_Max].SetFloat(maxVol);
	device->Property(BasicDevice::EPropID::Value).SetFloat(VolumeToUnit(curVol, minVol, maxVol));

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

bool AlsaSource::Worker_HandleMessage(std::shared_ptr<Message> message, WorkerData& workerData)
{
	DeviceMessage& deviceMessage = (DeviceMessage&)*message.get();
	AlsaDevice* alsaDevice = (AlsaDevice*)deviceMessage.mDevice;

	int deviceID = alsaDevice->mIDInt;
	const char* cardID          = alsaDevice->mPropertyData[AlsaDevice::Prop_CardID].GetString();
	const char* elemName        = alsaDevice->mPropertyData[AlsaDevice::Prop_ElemName].GetString();
	const AlsaDevice::Type type = alsaDevice->mPropertyData[AlsaDevice::Prop_Type].GetEnum<AlsaDevice::Type>();
	const BasicDevice::EPropID propID = (BasicDevice::EPropID)deviceMessage.mChangedPropID;

	MixerHelper help(cardID, elemName);
	if (help.mElem)
	{
		switch(propID)
		{
		case BasicDevice::EPropID::Enabled:
			{
				bool enabled = alsaDevice->Property(propID).GetBool();
				
				//printf("AlsaSource: set %d (%s/%s) enabled %d\n", deviceID, cardID, elemName, enabled);
				switch(type)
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

		case BasicDevice::EPropID::Value:
			{
				float min = alsaDevice->mPropertyData[AlsaDevice::Prop_Min].GetFloat();
				float max = alsaDevice->mPropertyData[AlsaDevice::Prop_Max].GetFloat();
				float value = alsaDevice->Property(propID).GetFloat();
				long longValue = (long)UnitToVolume(value, min, max);

				printf("AlsaSource: set %d (%s/%s) value %.02f\n", deviceID, cardID, elemName, value);
				switch(type)
				{
				case AlsaDevice::Type::Playback:
					snd_mixer_selem_set_playback_volume_all(help.mElem, longValue);
					break;
				case AlsaDevice::Type::Capture:
					snd_mixer_selem_set_capture_volume_all(help.mElem, longValue);
					break;
				}
			}
			break;
		}
	}

  return true;
}
