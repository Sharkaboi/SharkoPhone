#!/bin/sh
# Render the concept images from concept.scad. Run from this folder: sh render.sh
# OPENSCAD = the openscad command (on Windows, the path to openscad.com).
OS="${OPENSCAD:-openscad}"
run() { "$OS" "$@" --imgsize=1600,1100 --colorscheme=Tomorrow --viewall --autocenter concept.scad 2>&1 | grep -E "WARN|ERROR"; }
run -o top.png       --projection=o --camera=90,70,0,0,0,0,330
run -o assembled.png -D lid_a=0.3   --camera=90,62,10,58,0,28,430
run -o exploded.png  -D explode=1 -D lid_a=0.5 --camera=90,62,45,58,0,28,520
exit 0
