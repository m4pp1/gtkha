#!/bin/bash
CONFIG=simple
if [ -n "$1" ]; then
	CONFIG=$1
fi

LAYOUT=data/${CONFIG}.layout.yaml
MODULES=data/${CONFIG}.modules.ini

if ! [ -f $LAYOUT ]; then
	echo abort: missing ${LAYOUT}
	exit 1
fi

if ! [ -f $MODULES ]; then
	echo abort: missing ${MODULES}
	exit 1
fi

unlink data/layout.yaml 2>/dev/null
unlink data/modules.ini 2>/dev/null
unlink data/theme.ini 2>/dev/null

ln -s $(pwd)/$LAYOUT data/layout.yaml
ln -s $(pwd)/$MODULES data/modules.ini
ln -s $(pwd)/data/theme.ini.sample data/theme.ini
