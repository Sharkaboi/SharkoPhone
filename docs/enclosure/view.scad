// Colours the rendered parts for the pictures (render.sh). dir = folder with the STL files, made by render.sh.
dir = "build"; lift = 0; lid_a = 1; inside = true; lid = true;
BLACK = "#2b2b2e"; GREY = "#4a4a50"; WHITE = "#f2f0ea"; GREEN = "#1D9E75"; ORANGE = "#e8743b"; STEEL = "#c9c9c4"; DARK = "#6a6a70";
module p(names, c, a = 1) color(c, a) for (n = names) import(str(dir, "/", n, ".stl"));
p(["base"], GREY); p(["a_sd_bracket", "a_sd_bar", "a_port", "a_base_dog"], DARK);
if (inside) { p(["frdm", "audio", "power", "touch", "ladder", "sd"], GREEN); p(["frdm_plugs", "audio_plugs", "power_plugs", "a_jack_cover"], DARK); }
if (lid) translate([0, 0, lift]) {
    p(["keys", "toggle"], STEEL); p(["legend_up", "a_tube", "knobs", "a_knob"], WHITE); p(["stylus", "a_caps"], ORANGE);
    p(["a_keyplate", "a_bezel"], BLACK); p(["a_strips", "a_oled_bar", "a_dogs", "a_pad_bar"], DARK);
    p(["pots", "encoder", "oled", "speaker", "buttons"], "#3f6fa8");
    p(["a_lid"], BLACK, lid_a);
}
