#!/bin/bash
echo "hello $1!"
WAYLAND_DISPLAY=wayland-1 swayidle -w \
        timeout $1 './scripts/swayidle/swaymsg.py blanked && wlopm --off \*' \
        resume     './scripts/swayidle/swaymsg.py awake   && wlopm --on \*'
