#!/bin/bash
# wayland-scanner is part of the apt libwayland-bin package (don't use wayland-scanner++)
# write to .c files, not .cpp :P
for f in Protocols/*.xml; do
    base=$(basename $f .xml)
    echo $base
    wayland-scanner client-header < Protocols/${base}.xml > ${base}.h
    wayland-scanner private-code < Protocols/${base}.xml > ${base}.c
done
