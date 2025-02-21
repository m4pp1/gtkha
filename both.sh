#!/bin/bash
cd "$(dirname "$0")"
./build.sh
if [ $? -eq 0 ]
then
	echo "running..."
	killall server.py
	GTK_THEME="Dracula" ./gtkha
else
	echo "build failed"
fi
