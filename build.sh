#!/bin/bash

# first use:
#   clone (with something like): git clone odroid:/root/git_src/gtkha
#   cd gtkha
#   sudo apt-get install cmake
#   find apt-packages to 'sudo apt-get install'
#     (names on the right, check which defines are used in CMakeLists.txt): grep "#apt:" CMakeLists.txt
#     eg. libgtk-3-dev libcurl4-openssl-dev libasound2-dev libwayland-dev libmpv-dev libwebkit2gtk-4.1-dev gstreamer1.0-fdkaac
#   once: cmake .
#   ./build.sh
#   setup a config, eg. using: ./symlink.sh
#   tweak modules.ini (eg. if under x11: favour that screen saver, probably you don't have 'sparkfun')
#   somehow acquire data for secrets.ini (i'll try to improve this or give a sample)
#   see header comment MPD.cpp for how to configure a local mpd server, database, share (i'd favour mpv now)
# vscode
#   extensions: 
#      c/c++, c/c++ extension pack
#      cmake, cmake tools (may already be installed)
#      hex editor (not necessary, but nice)
#      python, python debugger, pylance (last two come with python afaics)
#   connect to remote ssh host, remember to pass -Y along with the host name to get x11 forwarding
# wsl
#   ref https://code.visualstudio.com/docs/remote/wsl
#   setup as above and cd into dir
#   download the server: code .
#   in launch.json change WEBKIT_DMABUF_RENDERER_FORCE_SHM to WEBKIT_DISABLE_DMABUF_RENDERER
#   fix external ping: sudo setcap 'cap_net_raw+p' /bin/ping
#   fix local ping: https://superuser.com/questions/1449775/windows-wsl-2-cant-ping-host-machine

# prebuild...
# running a script doesn't change cwd to the folder it is inside
# and since the script contains paths relative to the script we need this
if [ ! -f src/Modules/OpenMeteo/WeatherDescriptions.h ]; then
	echo "Configuring weather module: due to missing files"
	pushd scripts > /dev/null
	./setupWeather.py
	popd > /dev/null
else
	echo "Skipping weather configure: see script source if build issues with WeatherDescriptions"
fi

# actual build
cmake --build .
