#!/bin/bash
# if you get parser errors, update valgrind: https://root-forum.cern.ch/t/memory-check-with-valgrind/10792/5
./build.sh && config=Debug G_SLICE=always-malloc G_DEBUG=gc-friendly valgrind --leak-check=full --suppressions=/usr/share/gtk-3.0/valgrind/gtk.supp --suppressions=/usr/share/glib-2.0/valgrind/glib.supp --suppressions=misc.supp ./gtkha $@
