#!/bin/bash
# - WAYLAND_DISPLAY
#   under wayfire my display was wayland-1
#   under labwc its wayland-0
# - GTK_TEST_TOUCHSCREEN
#   see comment in launch.json
GTK_TEST_TOUCHSCREEN=1 WAYLAND_DISPLAY=wayland-0 ./gtkha
