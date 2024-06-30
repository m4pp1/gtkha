#!/bin/bash
./build.sh
if [ $? -eq 0 ]
then
	echo "running..."
	killall server.py
	./gtkha
else
	echo "build failed"
fi
