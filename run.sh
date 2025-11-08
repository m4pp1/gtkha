#!/bin/bash
cd "$(dirname "$0")"

# to run on desktop startup see https://forums.raspberrypi.com/viewtopic.php?t=314455 (eg. create ~/.config/autostart/gtkha.desktop)

echo "running..."
# SparkFunModule kills its server.py on startup, but we can run two instances of gtkha and they'll both use it
killall gtkha

# dracula theme: https://draculatheme.com/gtk
# git clone https://github.com/dracula/gtk/
# mv 'gtk' directory to /usr/share/themes and rename 'gtk' to 'Dracula'
WEBKIT_DMABUF_RENDERER_FORCE_SHM=1 GTK_THEME="Dracula" ./remote.sh
