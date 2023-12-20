#!/bin/bash
./build.sh
if [ $? -eq 0 ]
then
	echo "running..."
	./gtkha
else
	echo "build failed"
fi
