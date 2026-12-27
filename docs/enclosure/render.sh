#!/bin/sh
# Pictures of the case (~2 min). Run from this folder: sh render.sh
# OPENSCAD = the openscad command (on Windows, the path to openscad.com).
export OS="${OPENSCAD:-openscad}"
mkdir -p build
echo base a_lid legend_up a_keyplate a_bezel a_oled_bar a_sd_bracket a_sd_bar a_dogs a_base_dog a_strips a_caps a_tube a_port a_pad_bar a_jack_cover a_knob \
     frdm frdm_plugs audio audio_plugs power power_plugs touch ladder sd pots encoder toggle oled speaker buttons jack pads keys stylus knobs |
    tr ' ' '\n' | xargs -P 8 -I{} sh -c '"$OS" -D "part=\"{}\"" -o build/{}.stl case.scad 2>&1 | grep -E "WARN|ERROR"'
run() { o=$1; shift; "$OS" -o $o "$@" --imgsize=1600,1130 --colorscheme=Tomorrow view.scad 2>&1 | grep -E "WARN|ERROR"; }
run top.png       --projection=o --camera=90,70,0,0,0,0,400 &
run assembled.png --camera=90,70,20,52,0,24,500 &
run back.png      --camera=90,70,20,65,0,205,480 &
run exploded.png  -D lift=70 --camera=90,70,50,60,0,24,640 &
run inside.png    -D lid=false --camera=90,75,10,35,0,0,480 &
wait
