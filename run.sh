#!/bin/bash
cd "$(dirname "$0")"

# to run on desktop startup see https://forums.raspberrypi.com/viewtopic.php?t=314455 (eg. create ~/.config/autostart/gtkha.desktop)

echo "running..."
# SparkFunModule kills its server.py on startup, but we can run two instances of gtkha and they'll both use it
killall gtkha

# install dracula colour theme:
# - dracula theme: https://draculatheme.com/gtk
# - git clone https://github.com/dracula/gtk/
# - mv 'gtk' directory to /usr/share/themes and rename 'gtk' to 'Dracula'
# they also have an icon pack but i'm not nuts about it
# you can view icons with gtk3-icon-browser from: apt install "gtk-3-examples"
# - on a limited size display:
# - use cursor keys to select section
# - use mouse wheel to browse icons
#
# configuring themes
#   'reset' refers to default pi light theme in trixie)
#   you can change these while apps are running, it's dynamic
# gtk-theme
#	show:  gsettings get org.gnome.desktop.interface gtk-theme
#	path:  /usr/share/themes
#	set:   gsettings set org.gnome.desktop.interface gtk-theme "Dracula"
#	reset: gsettings set org.gnome.desktop.interface gtk-theme "PiXtrix"
# icon-theme
#	show:  gsettings get org.gnome.desktop.interface icon-theme
#	path:  /usr/share/icons
#	set:   gsettings set org.gnome.desktop.interface icon-theme gnome
#	reset: gsettings set org.gnome.desktop.interface icon-theme PiXtrix
# org.gnome.desktop.wm.preferences theme
#   i ignored this, but it also exists
WEBKIT_DMABUF_RENDERER_FORCE_SHM=1 GTK_THEME="Dracula" ./remote.sh
