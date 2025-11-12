#!/bin/bash
cd "$(dirname "$0")"

# to run on desktop startup see https://forums.raspberrypi.com/viewtopic.php?t=314455 (eg. create ~/.config/autostart/gtkha.desktop)

echo "running..."
# SparkFunModule kills its server.py on startup, but we can run two instances of gtkha and they'll both use it
killall gtkha

# note GTK_THEME=, see THEME.md
GDK_BACKEND=x11 WEBKIT_DMABUF_RENDERER_FORCE_SHM=1 GTK_THEME="Dracula" ./remote.sh
