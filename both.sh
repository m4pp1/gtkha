#!/bin/bash
cd "$(dirname "$0")"
./build.sh
if [ $? -eq 0 ]
then
	./run.sh
else
	echo "build failed"
fi
