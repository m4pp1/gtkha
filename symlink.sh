#!/bin/bash
unlink data/layout.yaml
unlink data/modules.ini
unlink data/theme.ini
ln -s $(pwd)/data/layout.yaml.sample data/layout.yaml
ln -s $(pwd)/data/modules.ini.sample data/modules.ini
ln -s $(pwd)/data/theme.ini.sample data/theme.ini
