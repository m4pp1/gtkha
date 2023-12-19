#!/bin/bash
# gcc `pkg-config --cflags gtk+-3.0` -o gtkha.o gtkha.cpp `pkg-config --libs gtk+-3.0`

#LIBS="gtk+-3.0 libcurl alsa"
##gcc `pkg-config --cflags $LIBS` -o gtkha.o gtkha.cpp json.cpp curl.cpp hue.cpp nest.cpp uidevice.cpp worker.cpp tiny-json.c `pkg-config --libs $LIBS` -lstdc++

cmake --build .
