#!/bin/bash
./build.sh
if [ $? -eq 0 ]
then
	./gtkha.o
else
	echo "build failed"
fi
