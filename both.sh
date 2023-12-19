#!/bin/bash
./build.sh
if [ $? -eq 0 ]
then
	./gtkha
else
	echo "build failed"
fi
