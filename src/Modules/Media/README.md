# Function
Media playback: basic playback controls and file browser

Can also 'embed' video (to some extent) with MPV

When a media library is used, we also show the results of iterating through the file-system. Files not in the library appear italic, using Scan should fix.

# Dependencies
apt (also see sections below):
* mpd: mpd
* mpv: mpv

Modules: 
* (optional): WebServer (see below)

# Config
## layout.yaml
The 'Chooser' lets you browse folders and queue things to play
```
    chooser:
      id: chooser
```

'Main' shows basic track information and has pause, skip etc buttons
```
    mpdmain:
      id: mpdmain
      label: MPD
      fillparent: 0
```

'Host' is a container which we'll (theoretically) play video inside.
In practice we look it up by alias and control visibility of the mpv window based on if the stack page containing this entry is the focussed page
```
      mediahost:
        alias: mediahost
        fillparent: true
```

## modules.ini
Just needs to be enabled by placing one of these 3 in the main [modules] block (yes, this is slightly weird syntax)
```
#Media=MPDPlayer,MPDDatabase # MPD player and database
#Media=MPVPlayer,SubsonicDatabase # MPV player with subsonic database wrapping your library (gonic is a nice one)
Media=MPVPlayer # MPV player with no database (just local playback)
```
For MPV, you can add key/value pairs to [mpv.pairs] to tweak playback (see office.modules.ini)

## secrets.ini
See Subsonic below

# WebServer
On startup, if the Webserver module exists, we attach to its WebHook interface.

We just add a row which supports pause/unpause (tbh: debug) and so you can paste in a url from a pc (eg. youtube) and we can play it on our MPV instance.

# Setting up
## Mounting a remote music share
* configure a samba share on your remote machine
* cifs mount it with
  ```
  sudo apt-get install cifs-utils # install cifs support
  sudo mkdir /mnt/music # make a mount point
  # (ensure /mnt and /mnt/music are go+rx)
  sudo mount -t cifs //odroid/music /mnt/music # mount remote share into /mnt/music (or: scp homeassistant:/home/mappy/mountmusic.sh ~)
  ```

## MPV
* needs USE_MPV TRUE in CMakeLists.txt
* as mentioned above just install mpv from apt (iirc, this comes with yt-dl required to stream from twitch and youtube)
* for 'mediahost' window embedding (my recollection of this is extremely sketchy)
  * under x11, the mpv window can be embedded into a parent window of your choice by setting the "wid" parameter (which i do)
  * window embedding under wayland is not great. my workaround is to run gtkha with GDK_BACKEND=x11 (in run.sh and launch.json). now GetWindowID() in MPVPlayerModule::OnPageChanged() is able to use this old mechanism. see my commit titled "mpvembed: xwayland embedding first pass"
  * failing that if you search rc.xml in MPVPlayerModule.cpp this sets the mpv window size for windows with a known title, which we set
  * hopefully the situation will improve, see https://mpv.io/manual/stable/#embedding-into-other-programs-libmpv and https://github.com/mpv-player/mpv-examples/tree/master/libmpv. a wayland extension to handle this was being proposed but i've lost track of this
* i've not got accellerated video working on pi (see https://forums.raspberrypi.com/viewtopic.php?t=358824) and "vo" in MPVPlayerModule.cpp. my workaround is to reduce quality (see modules.ini suggestion above)

## Subsonic
Media library for subsonic requires config in secrets.ini
```
[subsonic]
server=http://SERVER:PORT
user=BLAH
password=BLAH
```
Per the note above, current integration with MPV means we don't require a Subsonic database, but having one encourages me to make sure files are visible to it (for its Web UI etc).

We'll also stream the files via Subsonic, rather than playing the local file.

## MPD
general
* needs USE_MPD TRUE in CMakeLists.txt
* general audio test:
  ```
  speaker-test -t wav -c 2 -D default
  ```
apt packages
* sudo apt-get install
  ```
  mpd   # the daemon
  mpc   # command line player (optional)
  ncmpc # ncurses mpc (optional)
  ```
* sudo systemctl enable mpd
* sudo systemctl start mpd # pay attention to log (ie. run 'systemctl status mpd' and check is ok)

pulseaudio
* on pi5, set your default audio device to pulseaudio
  * when i wrote this originally this required: 
    ```
    sudo raspi-config
    advanced options -> audio config -> PulseAudio
    ```
  * now there's an option in system -> audio, i'm going to assume pulse is the default
* pulseaudio runs as a user service, not a system service (consequently it can't see pulseaudio to be able to output to bluetooth)
* accessing user services: systemctl --user status pulseaudio.service
* allow mpd to use pulseaudio
  * ref https://askubuntu.com/questions/555103/mpd-with-pulseaudio
  * change /etc/mpd.conf roughly as shown (the post below suggested using "127.0.0.1" instead of "localhost")
  * search 'pulse', we're aiming to uncomment the block it's in, giving us:
    ```
    audio_output {
      # mappy
      type "pulse"
      name "My PULSE Device"
      server "127.0.0.1"
    }
    ```
  * you can leave the remainder of the block commented out
  * as per https://mpd.readthedocs.io/en/stable/user.html#listeners uncomment this in /etc/mpd.conf
    ```
    bind_to_address "/var/run/mpd/socket"
    ```
  * add the following to the end of /etc/pulse/default.pa
    ```
    # mappy: https://askubuntu.com/questions/555103/mpd-with-pulseaudio
    load-module module-native-protocol-tcp auth-ip-acl=127.0.0.1
  * then
    ```
    systemctl --user restart pulseaudio
    ```
  * incidentally ffmpeg has similar issues, ie. this works as local user but not 'su'd as mpd: ffmpeg -i test.mp3 -f pulse bluez_sink.AC_80_0A_1F_54_85.a2dp_sink

library
* configure a samba share in the music database (see above), then in /etc/mpd.conf - change your music_directory, eg.
  ```
  music_directory "/mnt/music"
  ```
* then likely force a library update and wait
  ```
  mpc update
  journalctl -u mpd -f # we should see lots of "update: added <stuff>"
  ```
* (if you installed them) you can test adding files to the queue with 'mpc add PATH' 'mpc status' 'mpc stop' etc (or just use ncmpc)
