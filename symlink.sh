#!/bin/bash
unlink data/layout.yaml
unlink data/modules.ini
unlink data/theme.ini
if [ "$1" == "kitchen" ]; then
	LAYOUT=kitchen.layout.yaml.sample
	MODULES=kitchen.modules.ini.sample
else
	LAYOUT=layout.yaml.sample
	MODULES=modules.ini.sample
fi

ln -s $(pwd)/data/$LAYOUT data/layout.yaml
ln -s $(pwd)/data/$MODULES data/modules.ini
ln -s $(pwd)/data/theme.ini.sample data/theme.ini
