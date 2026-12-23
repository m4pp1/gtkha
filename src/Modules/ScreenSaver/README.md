# Function
Interaction with screen-savers (eg. enable, forcing blank and unblank).

# Dependencies
apt: 
* all: 'wlopm' is run from main() to wake displays at startup (see code there. obviously not much use under x11)
* SwayIdleScreenSaver: 'swayidle' and 'wlrctl' to wake the screen
* WayfireScreenSaver: (see USE_WAYFIRE in CMakeLists.txt)
* X11ScreenSaver: legacy x11 support (see USE_X11 in CMakeLists.txt)

Modules: none

# Config
## layout.yaml
None

## modules.ini
Select a screensaver in [modules] by choosing one of
```
# screensaver:
# - swayidle best under wayland+labwc (see also notes in SwayIdleScreenSaverModule.cpp)
SwayIdleScreenSaver=
# - wayfire under wayland+wayfire
#WayfireScreenSaver=
# - x11
#X11ScreenSaver=
```

Screen saver timeout can be set in the generic block
```
[ScreenSaver]
seconds=30
```

# Notes
## InputEater
This (theoretically, may be broken currently) consumes the first touchscreen click which woke the display.

## SwayIdleScreenSaver
* I'd advise this for Wayland
* Starts up its own server in cpp
* Relaunches 'swayidle', using ./scripts/swayidle/client.py as a callback script to notify us when we sleep/wake

## WayfireScreenSaver
* This initially seemed to be the right way to interact with Wayland as it does all the cool-kids stuff like having it generate headers for you
* However, amongst other things, extension availablility meant it ended up just hacking wayfire.ini and the whole thing collapsed into a mess
* I'd like to try and get this working again one day

## X11ScreenSaver
* Legacy

# Bangs
* ss_enable: enable screen saver
* ss_disable: disable screensaver
* ss_is_enabled: check if screen saver is enabled
* ss_blanknow: force blank now
* ss_unblanknow: force unblank now (eg. to wake display)
