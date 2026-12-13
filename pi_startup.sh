#!/bin/bash
# see page 26 of https://github.com/thagrol/Guides/blob/main/boot.pdf
cd "$(dirname "$REALNAME")"

# create an accessable gtkha
# (don't call it gtkha without the .sh, as i killall that)
sudo ln -sr ./run.sh /usr/local/bin/gtkha.sh

# add to autostart
mkdir ~/.config/autostart
ln -sr ./gtkha.desktop ~/.config/autostart/gtkha.desktop

# now from the start menu: shutdown, then reboot
