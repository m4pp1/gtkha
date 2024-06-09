#!/bin/bash

# first use:
#   clone (with something like): git clone odroid:/root/git_src/gtkha
#   cd gtkha
#   sudo apt-get install cmake
#   find apt-packages to 'sudo apt-get install': head -n20 CMakeLists.txt
#   cmake .
#   copy config: scp homeassistant:/home/mappy/gtkha/gtkha.ini .
#   see header comment MPD.cpp for how to configure a local mpd server, database, share

cmake --build .
