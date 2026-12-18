#!/bin/bash

# first use:
# - clone (with something like one of these):
#   - git clone https://github.com/m4pp1/gtkha
#   - git clone bigpi:/root/git_src/gtkha
# - cd gtkha
# - sudo apt-get install cmake
# - find apt-packages to 'sudo apt-get install'
#   - first, open CMakeLists.txt, and change any of set()s you want to disable are FALSE
#   - now either
#     - (simplest) iteratively run this until you have satisfied the (apt) packages cmake asks for
#     - run: grep "#apt:" CMakeLists.txt
#       (ensuring you have 'core' ones and tediously manually skipping those which are FALSE)
#       and add the apt packages listed (to the right of #apt: )
#   - example: sudo apt-get install libgtk-3-dev libcurl4-openssl-dev libasound2-dev libwayland-dev libmpv-dev libwebkit2gtk-4.1-dev gstreamer1.0-fdkaac
# - run this script, ie. ./build.sh
# - setup a config, eg. using: ./symlink.sh
# - tweak modules.ini (eg. if under x11: favour that screen saver, probably you don't have 'sparkfun')
# - somehow acquire data for secrets.ini (i'll try to improve this or give a sample)
# - see header comment MPD.cpp for how to configure a local mpd server, database, share (i'd favour mpv now)
# vscode
# - extensions: 
#   - c/c++, c/c++ extension pack
#   - cmake, cmake tools (may already be installed)
#   - hex editor (not necessary, but nice)
#   - python, python debugger, pylance (last two come with python afaics)
# - running
#   - open command palette (ctrl-shift p), connect to remote ssh host
#   - remember to pass -Y along with the host name to get x11 forwarding (if you'd like to run the ui locally, instead of on the remote machine)
# wsl
# - ref https://code.visualstudio.com/docs/remote/wsl
# - setup as above and cd into dir
# - download the server: code .
# - in launch.json change WEBKIT_DMABUF_RENDERER_FORCE_SHM to WEBKIT_DISABLE_DMABUF_RENDERER
# - fix external ping: sudo setcap 'cap_net_raw+p' /bin/ping
# - fix local ping: https://superuser.com/questions/1449775/windows-wsl-2-cant-ping-host-machine
# - setup venvs: anywhere i mention venvs be on the lookout for their setup to error, do as it suggests (eg. install python3.11-venv)

# easy early out
if ! [ -x "$(command -v cmake)" ]; then
	echo "CMake not installed"
	exit 1
fi

# check if we need initial cmake .
if [ ! -f CMakeCache.txt ]; then
	echo "CMake cache missing: initializing"
	cmake .
fi

# prebuild...
# running a script doesn't change cwd to the folder it is inside
# and since the script contains paths relative to the script we need this
if [ ! -f data/weather/0d.png ]; then
	echo "Configuring weather module: due to missing files"
	pushd scripts > /dev/null
	./setupWeather.py
	popd > /dev/null
else
	echo "Skipping weather configure: see script source if build issues with WeatherDescriptions"
fi

# actual build
cmake --build .
