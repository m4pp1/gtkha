# Function
Enumerate and control audio devices via ALSA interface

# Dependencies
apt: disable USE_ALSA in CMakeLists.txt or install package libasound2-dev

Modules: none

# Related
* Output enumeration script (though device names differ):
  * ./scripts/audio_output.py
  * originally intended for use with a Select, but bluetooth reconnect issues moved it towards ./scripts/audio_reset.sh, see examples
* Loopback (see below)

# Config
modules.ini section: none

layout.yaml:
```
alsa:
    # id matching the source name, run gtkha with -list to get a list of available ones
    # the id is the text between "iniID:" and "/"
    id: Capture-PulseAudio-capture
    # short label
    label: Master Input # master loopback (just leave this on, loudish without clipping)
```

# Additional
Just moved this information from cpp
```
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
```
