// The case (DECISIONS D25). Units mm, seen as assembled: x = left to right, y = front (player) to
// back, z = up from the table.
// One part, ready to print:  openscad -D 'part="lid"' -o lid.stl case.scad     (names: end of file)
// Anything whose size is uncertain is its own small part, so a wrong guess never costs a big reprint.
part = "assembly";
lift = 0;                              // assembly: gap between base and lid
lid_a = 1;                             // assembly: lid opacity
show_parts = true;                     // assembly: draw the electronics
labels = true;                         // false: a lid without its lettering, renders much faster
$fn = 48;

/* [Print: 0.6 nozzle, first layer 0.3, then 0.24 (base: 0.3)] */
ink = 0.3;                             // depth of the white lettering: exactly the first layer

/* [Shell] */
W = 180; D = 140; H = 45; R = 5;
wall = 2.4; floor_t = 2.2; lid_t = 2.2;
LU = H - lid_t;                        // lid underside
split = 37;                            // base below, lid above
cols = [[6.9, 6.9], [173.1, 6.9], [6.9, 77], [125.7, 132.9], [173.1, 133.1]];   // lid screws, from below
col_z = 22;                            // lid posts end here on the base columns

/* [Bought parts: measured, or from the board layouts] */
insert = 3.9;                          // hole for a brass M3 insert
insert_l = 9;                          // depth for the 8 mm ones
bz = 6.0;                              // underside of the small boards
frdm = [5.65, 85.2, 6.2];              // its front-left mounting hole, and its underside
usb_y = [103.73, 118.85];              // J11 (sound, drive), J10 (programming)
led = [100.93, 91.79];                 // the FRDM's RGB LED
audio = [12.6, 2.9];                   // corners of the two green boards
power = [57, 27.3];
spk = [151, 113.5]; spk_d = 40.0; spk_rim = 2.0; gasket = 0.8;    // rim: TO MEASURE
window = [30, 122.6];                  // middle of the screen's picture
oled_w = 24.7; oled_l = 26.5; oled_mid = 12.4;   // screen board; pin edge to the picture's middle: TO MEASURE
oled = [window[0], window[1] - oled_mid];        // middle of its pin edge; pins to the front
sd_x = 142.1; sd_w = 20; sd_l = 20; sd_out = 7.5; sd_shell = 1.5;    // TO MEASURE
jack = [162.4, 24];                      // aux-in, x and z
port = [92, 26.4]; port_d = 18.4;      // bass hole, x and z

/* [Panel] */
pots = [[18, 45.5, "VIBRATO"], [37, 45.5, "CUTOFF"], [18, 69, "VOLUME"], [37, 69, "TUNING"]];
encoder = [69, 119]; toggle = [116, 118];
btn_pitch = 19; octave = [18, 21]; menu = [11, 99.5];             // first button of each row
plate = [50.4, 32]; plate_w = 126; plate_l = 56; plate_t = 3;     // key plate
key_pitch = 9.2; key_x0 = plate[0] + 7.8;
tray = [46, 168]; tray_y = 9.4;        // stylus tray
pads_x = 54.25; pads_y = 17.5; pad_pitch = 24.2;

/* [Clamps ("dogs"): one screw, a toe that presses on a board, the key plate or the speaker] */
boss_h = 8; dog_t = 3;
dogs = [[64, 92.9, [-90]], [88, 92.9, [-90]], [129.5, 92.9, [-90, 43.8]], [171.8, 92.9, [-90, 135.3]]];
base_dog = [97.6, 12];                 // between the touch board and the ladder

module at(p) translate([p[0], p[1], len(p) > 2 ? p[2] : 0]) children();
module box(x0, x1, y0, y1, z0, z1) translate([x0, y0, z0]) cube([x1 - x0, y1 - y0, z1 - z0]);
module plan(o = 0) offset(delta = -o) offset(r = R) translate([R, R]) square([W - 2 * R, D - 2 * R]);
module inside(o) offset(r = max(0.3, R - o)) translate([R, R]) square([W - 2 * R, D - 2 * R]);
module ring(o1, o2, z0, z1) translate([0, 0, z0]) linear_extrude(z1 - z0)
    difference() { inside(o1); inside(o2); }

// ---------- lid (prints face down, no supports) ----------
cap_d = 8.5; body = 12.3; btn_h = 8; body_h = 3.6;
cage_w = body + 4.8; cage_h = 9.3; shoulder = 5.8;                 // cage bottom and button shoulder, below the lid

module boss(p, h = boss_h) at([p[0], p[1], LU - h]) cylinder(d = 9, h = h + 0.1);
module boss_hole(p, h = boss_h) at([p[0], p[1], LU - h - 0.01]) cylinder(d = insert, h = insert_l);

module cage(p, n) at([p[0], p[1], LU]) difference() {
    translate([-body / 2 - 2, -cage_w / 2, -cage_h]) {
        cube([(n - 1) * btn_pitch + body + 4, cage_w, cage_h + 0.1]);
        for (x = [0, (n - 1) * btn_pitch + body + 2]) translate([x, 0, -2]) cube([2, cage_w, 3]);  // keeps the strip square
    }
    for (i = [0 : n - 1]) translate([i * btn_pitch, 0, 0]) {
        translate([0, 0, -shoulder]) cylinder(d = 11.4, h = 20);
        translate([-body / 2, -body / 2, -cage_h - 3]) cube([body, body, cage_h - shoulder + 3]);
        for (s = [-1, 1]) translate([-4, s * 6.25 - 1, -cage_h - 1]) cube([8, 2, 2.6]);            // legs
    }
    for (i = [0.5 : n - 1.5]) translate([i * btn_pitch, 0, -cage_h - 1]) {                          // M2 screw, nut
        cylinder(d = 2.4, h = 5);
        translate([0, 0, 2.2]) linear_extrude(1.9) hull() for (y = [0, -20]) translate([0, y]) rotate(30) circle(d = 4.3 / cos(30), $fn = 6);
    }
}
module cap_hole() {                    // stem + 0.25, bevel, groove for the layer seam: tested
    d = cap_d + 0.25;
    translate([0, 0, LU - 1]) cylinder(d = d, h = 5);
    translate([-0.45, d / 2 - 0.1, LU - 1]) cube([0.9, 0.5, 5]);
    translate([0, 0, H - 0.4]) cylinder(d1 = d, d2 = d + 0.9, h = 0.45);
}
module pot_hole() translate([0, 0, LU - 1]) linear_extrude(5) intersection() { circle(d = 7.25); square([9, 6], center = true); }
module toggle_hole() translate([0, 0, LU - 1]) linear_extrude(5) intersection() { circle(d = 6.25); translate([-5, -3.125]) square([10, 5.6]); }

module tray_shape(g = 0) offset(delta = g) polygon([[-5.7, 1], [-5.7, -4.2], [-2.3, -7.6], [2.3, -7.6], [5.7, -4.2], [5.7, 1]]);
module tray_body(x0, x1, g) translate([x0, tray_y, H]) rotate([90, 0, 90]) linear_extrude(x1 - x0) tray_shape(g);

module grille() rotate(45) for (y = [-16.2 : 3.6 : 16.2]) let (h = sqrt(17.5 * 17.5 - pow(abs(y) + 1, 2)) - 1)
    hull() for (x = [-h, h]) translate([x, y]) circle(d = 2, $fn = 24);

module legend2d() {
    module t(x, y, s, size = 3.1, fat = 0.11) translate([x, y]) offset(delta = fat) text(s, size = size, font = "Liberation Sans", halign = "center", valign = "center");   // strokes >= 0.5: thinner ones are not printed
    for (p = pots) t(p[0], p[1] - 11.2, p[2], 3);
    t(octave[0], 11.6, "OCT –"); t(octave[0] + btn_pitch, 11.6, "OCT +");
    for (i = [0 : 2]) t(menu[0] + i * btn_pitch, menu[1] - 8, ["MODE", "SOUND", "SCREEN"][i]);
    t(encoder[0], encoder[1] - 11.5, "MENU"); t(toggle[0], toggle[1] - 9.5, "SPEAKER");
    t(93, 132, "SharkoPhone", 5.5, 0.2);
    for (i = [0 : 12]) t(key_x0 + i * key_pitch, 33.6, ["C", "C#", "D", "D#", "E", "F", "F#", "G", "G#", "A", "A#", "B", "C"][i]);
    for (i = [0 : 4]) translate([pads_x + i * pad_pitch, pads_y]) {
        difference() { offset(r = 1.5) translate([1.5, 1.5]) square([18.5, 8]); offset(r = 0.7) translate([1.5, 1.5]) square([18.5, 8]); }
        t(10.75, 5.5, str(i + 1), 3.6, 0.15);
    }
    translate(led) circle(d = 9);      // light window: white all the way through
}
module legend() translate([0, 0, H - ink]) linear_extrude(ink) legend2d();

module lid() difference() {
    union() {
        translate([0, 0, LU]) linear_extrude(lid_t - 1.2) plan();
        hull() { translate([0, 0, H - 1.21]) linear_extrude(0.01) plan(); translate([0, 0, H - 0.01]) linear_extrude(0.01) inside(1.2); }
        ring(0, wall, split, LU + 0.1);
        intersection() { tray_body(tray[0] - 1.4, tray[1] + 1.4, 1.4); box(0, W, 0, D, 20, H); }
        for (c = cols) at([c[0], c[1], col_z]) cylinder(d = 9, h = LU - col_z + 0.1);
        for (d = dogs) boss(d);
        for (x = oled_x) boss([oled[0] + x, window[1] + 1.4]);
        cage(octave, 2); cage(menu, 3);
        at([spk[0], spk[1], LU - 2.4]) cylinder(d = spk_d + 4, h = 2.5);                           // speaker pocket
        box(spk[0] - 9, spk[0] + 9, spk[1] + 19, spk[1] + 23, LU - 4.6, LU + 0.1);                 // and its fixed hook
        at([encoder[0] - 7.9, encoder[1] - 7.9, LU - 4]) cube([15.8, 15.8, 4.1]);                  // encoder body socket
        at([led[0], led[1], LU - 4]) cylinder(d = 8.8, h = 4.1);
        for (x = [plate[0] + 10, plate[0] + 63, plate[0] + 116]) {                                 // hooks for the key plate's front
            box(x - 7, x + 7, plate[1] - 2, plate[1] - 0.2, LU - plate_t - 2.3, LU + 0.1);
            box(x - 7, x + 7, plate[1] - 1, plate[1] + 1, LU - plate_t - 2.3, LU - plate_t - 0.25);
        }
    }
    ring(1.15, wall + 0.25, split - 0.1, split + 2.6);                                             // the base's tongue
    for (c = cols) at([c[0], c[1], col_z - 0.01]) cylinder(d = insert, h = insert_l);
    for (d = dogs) boss_hole(d);
    for (x = oled_x) boss_hole([oled[0] + x, window[1] + 1.4]);
    tray_body(tray[0], tray[1], 0);
    at([tray[1] - 3, tray_y, 30]) { cylinder(d = 4, h = 12); translate([0, 0, 7]) cylinder(d1 = 4, d2 = 6, h = 1); }   // cable
    box(plate[0] + 2, plate[0] + 124, plate[1] + 6, plate[1] + 50, LU - 1, H + 1);                 // key window
    box(plate[0] - 0.4, plate[0] + plate_w + 0.4, plate[1] - 0.2, plate[1] + plate_l + 0.4, LU - plate_t, LU);
    for (i = [0 : 4]) at([pads_x + i * pad_pitch + 0.25, pads_y + 1.2, LU - 1]) cube([21, 8.6, lid_t + 1 - 0.6]);
    for (i = [0 : 1]) at([octave[0] + i * btn_pitch, octave[1]]) cap_hole();
    for (i = [0 : 2]) at([menu[0] + i * btn_pitch, menu[1]]) cap_hole();
    for (p = pots) at([p[0], p[1]]) pot_hole();
    at([encoder[0], encoder[1], LU - 5]) { cylinder(d = 7.25, h = 10); translate([-6.3, -6.3, 0]) cube([12.6, 12.6, 5]); }
    at(toggle) toggle_hole();
    wedge(0); at([window[0], window[1], H - 0.01]) linear_extrude(1) square([29.2, 18.2], center = true);
    at([spk[0], spk[1], LU - 5]) {
        hull() for (y = [0, -0.4]) translate([0, y, 0]) cylinder(d = spk_d, h = 5);                // room to tilt it in under the hook
        translate([-25, -11, 0]) cube([12, 22, 5]);                                                // its terminals
        linear_extrude(10) grille();
    }
    at([led[0], led[1], 0]) cylinder(d = 6.15, h = H - ink);                                       // light tube
    if (labels) legend();
}
module lid_extra() {                   // added after the cuts
    box(spk[0] - 9, spk[0] + 9, spk[1] + 18.4, spk[1] + 21, LU - 4.6, LU - gasket - spk_rim - 0.2);   // hook ledge
    for (x = [tray[0] + 18, tray[1] - 30], s = [-1, 1]) at([x, tray_y + s * 5.75, H - 0.75]) rotate([0, 90, 0]) cylinder(r = 0.6, h = 12, $fn = 4);  // stylus snap
}
module whole_lid() { lid(); lid_extra(); }

// ---------- base ----------
module green_board(p, w, d, holes, lips) {     // two corner screws (M2.5), the cut edge under two lips
    for (h = holes) at([h[0], h[1], floor_t - 0.1]) difference() { cylinder(d = 7, h = bz - floor_t + 0.1); translate([0, 0, 0.6]) cylinder(d = 2.1, h = 9); }
    for (l = lips) if (l[0] > 0) {             // lip on the board's right edge, y from l[1]
        box(p[0] + w - 3, p[0] + w + 2.2, l[1], l[1] + 8, floor_t - 0.1, bz);
        box(p[0] + w + 0.6, p[0] + w + 2.2, l[1], l[1] + 8, bz - 0.1, bz + 4);
        box(p[0] + w - 0.8, p[0] + w + 2.2, l[1], l[1] + 8, bz + 1.95, bz + 4);
    } else {                                   // on its back edge, x from l[1]
        box(l[1], l[1] + 8, p[1] + d - 3, p[1] + d + 2.2, floor_t - 0.1, bz);
        box(l[1], l[1] + 8, p[1] + d + 0.6, p[1] + d + 2.2, bz - 0.1, bz + 4);
        box(l[1], l[1] + 8, p[1] + d - 0.8, p[1] + d + 2.2, bz + 1.95, bz + 4);
    }
}
module small_board(x0, x1, y0, y1, lip) {      // rests on corners, one end under a lip, the other under the shared dog
    for (x = [x0, x1 - 5], y = [y0, y1 - 1.5]) box(x, x + 5, y, y + 1.5, floor_t - 0.1, bz);
    for (y = [y0 - 1.3, y1 + 0.3]) box(x0, x1, y, y + 1, floor_t - 0.1, bz + 1.6);
    x = lip < 0 ? x0 - 0.4 : x1 + 0.4; s = lip;
    translate([x, 0, 0]) scale([s, 1, 1]) { box(0, 1.8, y0, y1, floor_t - 0.1, bz + 4); box(-1.4, 1.8, y0 + 6, y1 - 6, bz + 1.95, bz + 4); }
}
module usb_hole(y) translate([-1, y, frdm[2] + 1.6 + 1.93]) rotate([90, 0, 90]) linear_extrude(wall + 2) offset(r = 1.3) square([9.6 - 2.6, 4.15 - 2.6], center = true);

module base() difference() {
    union() {
        translate([0, 0, 1]) linear_extrude(floor_t - 1) plan();
        hull() { linear_extrude(0.01) inside(1); translate([0, 0, 1]) linear_extrude(0.01) plan(); }
        ring(0, wall, 1, split);
        ring(1.3, wall, split - 0.1, split + 2.4);                                                 // tongue
        for (c = cols) at(c) cylinder(d = 9.4, h = col_z);
        for (x = [0, 112], y = [0, 49]) at([frdm[0] + x, frdm[1] + y]) cylinder(d = 8, h = frdm[2]);
        for (y = [95, 121]) hull() {                                                               // plugging in USB pushes the board against these
            box(frdm[0] + 115.2, frdm[0] + 118.2, y, y + 6, floor_t - 0.1, frdm[2] + 2.6);
            box(frdm[0] + 115.2, frdm[0] + 122, y + 2, y + 4, floor_t - 0.1, floor_t);
        }
        green_board(audio, 36.8, 70, [[audio[0] + 3.35, audio[1] + 2.5], [audio[0] + 3.35, audio[1] + 67.3]], [[1, 13], [1, 63]]);
        green_board(power, 70, 51.9, [[power[0] + 2.5, power[1] + 3.35], [power[0] + 67.3, power[1] + 3.35]], [[0, 63], [0, 108]]);
        small_board(57.8, 92.8, 4.4, 24.4, -1);                                                    // touch board
        small_board(102.4, 146.4, 2.8, 25.8, 1);                                                   // ladder
        at(base_dog) cylinder(d = 9, h = bz + 1.6 + boss_h - plate_t);
        for (p = sd_posts) at(p) cylinder(d = 9, h = sd_top - 0.05);                      // SD bracket
        for (s = [-1, 1]) box(jack[0] + s * 7.4 - 1.1, jack[0] + s * 7.4 + 1.1, D - wall - 11, D - 1, floor_t - 0.1, jack[1] + 3.3);   // aux jack cheeks
        for (i = [0 : 2]) at([134 + 5 * i, 45 + (i % 2) * 4]) cylinder(d = 4, h = 14);             // stylus cable: weave it through
    }
    for (c = cols) at(c) { translate([0, 0, -1]) cylinder(d = 6.4, h = col_z - 3.4 + 1); translate([0, 0, col_z - 3.2]) cylinder(d = 3.4, h = 5); }  // 0.2 skin prints the bridge
    for (x = [0, 112], y = [0, 49]) at([frdm[0] + x, frdm[1] + y, frdm[2] - 5]) cylinder(d = insert, h = 9);
    at([base_dog[0], base_dog[1], bz + 1.6 + boss_h - plate_t - insert_l]) cylinder(d = insert, h = 20);
    for (p = sd_posts) at([p[0], p[1], sd_top - insert_l]) cylinder(d = insert, h = 20);
    for (c = cols) at([c[0], c[1], col_z]) cylinder(d = 9.6, h = H);                               // room for the lid's posts
    for (y = usb_y) usb_hole(y);
    translate([jack[0], D + 1, jack[1]]) rotate([90, 0, 0]) cylinder(d = 6.25, h = 9);
    box(jack[0] - 6.3, jack[0] + 6.3, D - 9, D - 1.2, jack[1] - 6.3, jack[1] + 3.3);
    translate([port[0], D + 1, port[1]]) rotate([90, 0, 0]) cylinder(d = port_d, h = 9);
    translate([sd_x, D - wall - 1, sd_z]) rotate([-90, 0, 0]) linear_extrude(9) { square([12.4, 2.2], center = true); circle(d = 9); }   // card + fingertips
}

// ---------- small parts ----------
sd_z = 9.2;                            // the card's middle
sd_y = D - sd_out - sd_shell;          // the board's back edge
sd_top = sd_z + 2.6;                   // and its upper face
module sd_bracket() {                  // pushing or pulling the card loads this, not the pins
    y1 = sd_y; y0 = y1 - sd_l; w = sd_w / 2; end = D - wall - 0.2;
    module pair(x0, x1, ya, yb, za, zb) for (s = [0, 1]) translate([sd_x, 0, 0]) mirror([s, 0, 0]) box(x0, x1, ya, yb, za, zb);
    difference() {
        box(sd_x - w - 1.5, sd_x + w + 1.5, y0 - 3, end, floor_t, 4.2);
        box(sd_x - 5, sd_x + 5, y0 + 3, y1 + 2, 0, 9);
    }
    pair(w, w + 1.5, y0 - 3, y1 + 2, 4, sd_top);                               // side walls
    pair(w - 2.2, w + 1, y0 - 3, y1 + 2, 4, sd_z + 1);                         // ledges
    pair(w - 2.5, w + 1, y1 + 0.15, y1 + 2.2, 4, sd_top);                      // back stops
    pair(5.75, 7.2, y1 + 2, end, 4, sd_z + 2);                                 // the card slides in between these
    pair(4.6, 6, y1 + 2, end, 4, sd_z - 0.6);
    box(sd_x - w - 1, sd_x + w + 1, y0 - 3, y0 - 0.15, 4, sd_top);             // front stop
    difference() {                                                             // closes the finger notch: the speaker needs an airtight case
        box(sd_x - 7.2, sd_x + 7.2, end - 1.2, end, 4, sd_z + 5);
        box(sd_x - 5.8, sd_x + 5.8, end - 3, end + 1, sd_z - 0.6, sd_z + 0.6);
    }
}
sd_posts = [[sd_x - 11.5, sd_y - sd_l - 7.6], [sd_x + 11.5, sd_y - sd_l - 7.6]];
module sd_bar() difference() {
    union() {
        hull() for (p = sd_posts) at([p[0], p[1], sd_top]) cylinder(d = 9, h = 3);
        for (s = [-1, 1]) box(sd_x + s * 8.9 - 0.9, sd_x + s * 8.9 + 0.9, sd_posts[0][1], sd_y - sd_l + 9, sd_top, sd_top + 3);
    }
    for (p = sd_posts) at([p[0], p[1], 0]) cylinder(d = 3.4, h = 30);
}
module dog(toes, reach) difference() {         // flat side out; toe 5.2: 0.2 of squeeze
    union() {
        cylinder(d = 10, h = dog_t);
        for (i = [0 : len(toes) - 1]) rotate(toes[i]) { translate([0, -4, 0]) cube([reach[i], 8, dog_t]); translate([reach[i] - 2.2, -4, 0]) cube([2.2, 8, dog_t + boss_h - plate_t + 0.2]); }
    }
    translate([0, 0, -1]) cylinder(d = 3.4, h = 20);
}
function reach(d) = [for (a = d[2]) a == -90 ? 7.2 : 11.4];
module place_dog(d) at([d[0], d[1], LU - boss_h - dog_t]) dog(d[2], reach(d));

module keyplate() at([plate[0], plate[1], LU - plate_t]) difference() {
    cube([plate_w, plate_l, plate_t]);
    for (i = [0 : 12]) translate([7.8 + i * key_pitch, 2.75, 0]) {
        translate([-4.1, 0, plate_t - 0.24]) cube([8.2, 50.5, 1]);
        translate([-1.75, 0.5, -1]) cube([3.5, 6.5, 9]);                                           // solder joint and wire
    }
}
module wedge(g) {                      // 45 degree sides: centres itself, no gap, prints without support
    hull() for (k = [[0, 0], [lid_t, lid_t]]) at([window[0], window[1], H - k[0] - 0.005]) linear_extrude(0.01) square([29.2 + 2 * k[1] - g, 18.2 + 2 * k[1] - g], center = true);
    at([window[0], window[1], LU - 1.5]) linear_extrude(1.6) square([33.6 - g, 22.6 - g], center = true);
}
module bezel() difference() {          // swap this part for another screen
    union() {
        wedge(0.2);
        for (s = [-1, 1]) box(oled[0] + s * (oled_w / 2 + 1.05) - 0.7, oled[0] + s * (oled_w / 2 + 1.05) + 0.7, oled[1] + 5, oled[1] + 23, LU - 2.7, LU - 1);
    }
    box(oled[0] - 12.65, oled[0] + 12.65, oled[1] + 4.5, oled[1] + 26, LU - 5, LU - 0.05);         // glass
    box(oled[0] - 6.5, oled[0] + 6.5, oled[1] - 1, oled[1] + 5, LU - 5, LU - 0.1);                 // pin solder
    at([window[0], window[1], LU - 1]) linear_extrude(1.6) square([23.2, 12.4], center = true);
    hull() { at([window[0], window[1], LU + 0.5]) linear_extrude(0.01) square([23.2, 12.4], center = true);
             at([window[0], window[1], H]) linear_extrude(0.01) square([26.4, 15.6], center = true); }
}
oled_x = [-21.6, 21.6];                // its two screws
module oled_bar() difference() {
    union() {
        box(oled[0] - 26, oled[0] + 26, window[1] - 3.1, window[1] + 5.9, LU - boss_h - 3, LU - boss_h);
        for (s = [-1, 1]) box(oled[0] + s * 10.8 - 1.4, oled[0] + s * 10.8 + 1.4, window[1] - 2.6, window[1] + 5.4, LU - boss_h - 0.1, LU - 1.5 - 1.2 + 0.15);
    }
    for (x = oled_x) at([oled[0] + x, window[1] + 1.4, 0]) cylinder(d = 3.4, h = H);
}
module strip(n) difference() {                 // holds the buttons up in their cage
    translate([-body / 2 + 0.3, -5.25, 0]) cube([(n - 1) * btn_pitch + body - 0.6, 10.5, 2.4]);
    for (i = [0.5 : n - 1.5]) translate([i * btn_pitch, 0, -1]) cylinder(d = 2.4, h = 9);
}
module cap() {
    cylinder(d = 10.8, h = 1.2);
    cylinder(d = cap_d, h = 5); translate([0, 0, 5]) cylinder(d1 = cap_d, d2 = cap_d - 1.2, h = 0.6);
}
module light_tube() difference() { cylinder(d = 6, h = H - 0.6 - 10); translate([0, 0, -1]) cylinder(d = 4.4, h = 60); }   // white; LED to window
module port_tube(l) difference() {             // l = 0: closed. Pushed in from outside, swapped by ear
    union() {
        cylinder(d = port_d + 3.6, h = 1.2); cylinder(d = port_d - 0.4, h = max(l, 6));
        for (a = [0, 120, 240]) rotate(a) translate([port_d / 2 - 0.4, -0.5, 1.2]) cube([0.4, 1, 4]);   // crush ribs
    }
    if (l > 0) { translate([0, 0, -1]) cylinder(d = port_d - 3.4, h = 60); translate([0, 0, -0.01]) cylinder(d1 = port_d - 1, d2 = port_d - 3.4, h = 1.2); }
    else translate([0, 0, 1.2]) cylinder(d = port_d - 3.4, h = 60);
}
module place_port(l) translate([port[0], D + 1.2, port[1]]) rotate([90, 0, 0]) port_tube(l);
module lid_test() intersection() {     // a corner of the real lid + the switch hole: holes, buttons, an insert, lettering
    children(); union() { box(0, 49, 0, 54, 0, H); box(104, 128, 104, 125, LU - 1, H); }
}
module usb_test() intersection() { base(); box(-1, 14, 96, 127, -1, 16); }        // checks the USB openings first

// ---------- the bought parts, for the pictures and the collision check ----------
module plug(x0, x1, y0, y1, z) box(x0 - 1.27, x1 + 1.27, y0 - 1.27, y1 + 1.27, z, z + 14);   // jumper housings
module m_frdm() at(frdm) {
    difference() { translate([-3, -3, 0]) cube([118, 55, 1.6]); for (x = [0, 112], y = [0, 49]) at([x, y, -1]) cylinder(d = 3.2, h = 9); }
    for (h = [[11.16, 34.02, 46.09, 48.63], [38.08, 55.86, 46.09, 48.63], [60.94, 99.04, 46.09, 48.63], [20.3, 38.08, 0.37, 2.91], [43.16, 55.86, 0.37, 2.91],
              [76.06, 93.84, 35.93, 35.93], [76.06, 93.84, 13.07, 13.07], [109.84, 112.38, 7.99, 41.01]])
        box(h[0] - 1.27, h[1] + 1.27, h[2] - 1.27, h[3] + 1.27, 1.6, 10.4);
    for (y = usb_y) box(-5.56, 3.5, y - frdm[1] - 4.47, y - frdm[1] + 4.47, 1.9, 5.2);
    box(94, 96.5, 5.3, 7.9, 1.6, 2.6);
}
module m_frdm_plugs() at(frdm) { plug(11.16, 55.86, 46.09, 48.63, 10.4); plug(20.3, 43.2, 0.37, 2.91, 10.4); plug(88.8, 93.84, 13.07, 13.07, 10.4); }
module m_audio() at([audio[0], audio[1], bz]) {
    cube([36.8, 70, 1.6]);
    box(3.6, 41.9, 2.6, 28.8, 12.1, 13.7); box(5, 30, 6, 25, 13.7, 19.4);            // DAC: board, then jack and capacitors
    box(13, 36, 4.4, 7, 1.6, 12.1); box(13, 36, 24.7, 27.3, 1.6, 12.1);
    box(9, 32, 39.5, 58, 12.1, 13.7);                                                // amp
}
module m_audio_plugs() at([audio[0], audio[1], bz]) { plug(21.9, 34.6, 33.6, 33.6, 10.1); plug(6.7, 6.7, 51, 53.6, 4.1); }
module m_power() at([power[0], power[1], bz]) { cube([70, 51.9, 1.6]); for (c = [1, 3, 6, 9, 12, 14]) box(6.9, c == 9 ? 42.5 : 22.2, 5.4 + 2.54 * c, 7.95 + 2.54 * c, 1.6, 10.1); }
module m_power_plugs() at([power[0], power[1], bz]) for (c = [1, 3, 6, 9, 12, 14]) plug(8.2, c == 9 ? 41.2 : 20.9, 6.7 + 2.54 * c, 6.7 + 2.54 * c, 10.1);
module m_touch() at([57.8, 4.4, bz]) { cube([35, 20, 1.6]); plug(3, 31, 1.6, 1.6, 4.1); plug(10, 23, 18.4, 18.4, 4.1); }
module m_ladder() at([102.4, 2.8, bz]) { cube([44, 23, 1.6]); plug(4, 40, 5.8, 5.8, 4.1); }
module m_sd() { y1 = D - sd_out - sd_shell; box(sd_x - sd_w / 2 + 0.2, sd_x + sd_w / 2 - 0.2, y1 - sd_l, y1, sd_z + 1, sd_z + 2.6);
    box(sd_x - 7.4, sd_x + 7.4, y1 - 13, y1 + sd_shell, sd_z - 1, sd_z + 1); box(sd_x - 5.5, sd_x + 5.5, y1, D, sd_z - 0.4, sd_z + 0.4);
    plug(sd_x - 6.35, sd_x + 6.35, y1 - sd_l + 1.6, y1 - sd_l + 1.6, sd_z + 5); }
module m_pots() for (p = pots) at([p[0], p[1], 0]) { translate([0, 0, LU - 10]) cylinder(d = 16.6, h = 9.9); box(-8, 8, -15, 0, LU - 7, LU - 0.1); translate([0, 0, LU - 1]) cylinder(d = 5.9, h = 10); }
module m_knobs() { for (p = pots) at([p[0], p[1], H + 0.5]) cylinder(d = 15, h = 12); at([encoder[0], encoder[1], H + 0.5]) cylinder(d = 15, h = 12); }
module m_encoder() at([encoder[0], encoder[1], LU]) { translate([-6, -6, -6.6]) cube([12, 12, 6.5]); translate([-9.5, -12, -8.2]) cube([26, 19, 1.6]);
    translate([16.5, -7, -10]) cube([22, 13, 5]); translate([0, 0, -1]) cylinder(d = 6.8, h = 7); }
module m_toggle() at([toggle[0], toggle[1], LU]) { translate([-6.8, -4, -18]) cube([13.6, 8, 17.9]); translate([0, -0.3, 0]) cylinder(d = 5, h = 7); translate([0, 0, 7]) rotate([-12, 0, 0]) cylinder(d = 3, h = 9); }
module m_oled() at([oled[0], oled[1], LU - 1.5]) { translate([-oled_w / 2, 0, -1.2]) cube([oled_w, oled_l, 1.15]); translate([-12.35, 4.8, -0.1]) cube([24.7, 16.9, 1.4]);
    translate([-5.1, 0.3, -3.7]) cube([10.2, 2.54, 2.5]); translate([-5.1, 0.3, -17.8]) cube([10.2, 2.54, 14]); }
module m_speaker() at([spk[0], spk[1], LU - gasket]) { translate([0, 0, -spk_rim]) cylinder(d = spk_d - 0.2, h = spk_rim); translate([0, 0, -6]) cylinder(d = 32, h = 5); }
module m_buttons() for (b = [[octave, 2], [menu, 3]], i = [0 : b[1] - 1]) at([b[0][0] + i * btn_pitch, b[0][1], LU - 9.4]) {
    translate([-6, -6, 0]) cube([12, 12, body_h - 0.02]); cylinder(d = 6.8, h = btn_h); for (s = [-1, 1]) translate([-3, s * 6.25 - 0.2, -3.5]) cube([6, 0.4, 4.5]); }
module m_jack() at([jack[0], 0, jack[1]]) { box(-6, 6, D - 1.2 - 14, D - 1.25, -3, 3); translate([0, D + 3, 0]) rotate([90, 0, 0]) cylinder(d = 5.9, h = 6); }
module m_keys() for (i = [0 : 12]) at([key_x0 + i * key_pitch - 4, plate[1] + 3, LU - 0.2]) cube([8, 50, 0.19]);
module m_stylus() translate([tray[0] + 0.6, tray_y, H - 1.9]) rotate([0, 90, 0]) { cylinder(d1 = 5.4, d2 = 11, h = 12.5); translate([0, 0, 12.5]) cylinder(d = 11, h = 98); translate([0, 0, 110.5]) cylinder(d = 10.8, h = 4); }

mocks = ["frdm", "frdm_plugs", "audio", "audio_plugs", "power", "power_plugs", "touch", "ladder", "sd", "pots", "encoder", "toggle", "oled", "speaker", "buttons", "jack", "keys", "stylus", "knobs"];
module mock(n) {
    if (n == "frdm") m_frdm(); if (n == "frdm_plugs") m_frdm_plugs(); if (n == "audio") m_audio(); if (n == "audio_plugs") m_audio_plugs();
    if (n == "power") m_power(); if (n == "power_plugs") m_power_plugs(); if (n == "touch") m_touch(); if (n == "ladder") m_ladder(); if (n == "sd") m_sd();
    if (n == "pots") m_pots(); if (n == "encoder") m_encoder(); if (n == "toggle") m_toggle(); if (n == "oled") m_oled(); if (n == "speaker") m_speaker();
    if (n == "buttons") m_buttons(); if (n == "jack") m_jack(); if (n == "keys") m_keys(); if (n == "stylus") m_stylus(); if (n == "knobs") m_knobs();
}
module strips() { at([octave[0], octave[1], LU - 11.8]) strip(2); at([menu[0], menu[1], LU - 11.8]) strip(3); }
module caps() for (b = [[octave, 2], [menu, 3]], i = [0 : b[1] - 1]) at([b[0][0] + i * btn_pitch, b[0][1], LU - 1.4]) cap();
module base_dog_part() at([base_dog[0], base_dog[1], bz + 1.6 + 5 + dog_t]) mirror([0, 0, 1]) dog([180, 0], [6.9, 6.9]);
module tube_part() at([led[0], led[1], 10]) light_tube();

BLACK = "#2b2b2e"; WHITE = "#f2f0ea"; GREEN = "#1D9E75"; ORANGE = "#e8743b"; STEEL = "#c9c9c4"; DARK = "#55555a";
module assembly() {
    color("#4a4a50") { base(); sd_bracket(); sd_bar(); base_dog_part(); place_port(12); }
    if (show_parts) {
        color(GREEN) { mock("frdm"); mock("audio"); mock("power"); mock("touch"); mock("ladder"); mock("sd"); }
        color(DARK) { mock("frdm_plugs"); mock("audio_plugs"); mock("power_plugs"); mock("jack"); }
    }
    translate([0, 0, lift]) {
        color(BLACK, lid_a) { whole_lid(); bezel(); }
        color(WHITE) { legend(); tube_part(); }
        color(BLACK) keyplate();
        color(STEEL) { mock("keys"); mock("toggle"); }
        if (show_parts) color(DARK) { mock("pots"); mock("encoder"); mock("oled"); mock("speaker"); mock("buttons"); }
        color("#4a4a50") { strips(); oled_bar(); for (d = dogs) place_dog(d); }
        color(WHITE) { mock("knobs"); }
        color(ORANGE) { caps(); mock("stylus"); }
    }
}

// ---------- parts, print side down ----------
module face_down() translate([0, D, H]) rotate([180, 0, 0]) children();
if (part == "assembly") assembly();
else if (part == "lid") face_down() whole_lid();
else if (part == "legend") face_down() legend();
else if (part == "base") base();
else if (part == "keyplate") translate([-plate[0], -plate[1], plate_t - LU]) keyplate();
else if (part == "bezel") face_down() bezel();
else if (part == "oled_bar") translate([0, 0, boss_h + 3 - LU]) oled_bar();
else if (part == "sd_bracket") translate([0, 0, -floor_t]) sd_bracket();
else if (part == "sd_bar") translate([0, 0, -sd_top]) sd_bar();
else if (part == "dogs") { for (i = [0 : 3]) translate([i * 24, 0, 0]) dog(dogs[i][2], reach(dogs[i])); translate([0, 24, 0]) dog([180, 0], [6.9, 6.9]); }
else if (part == "strips") { strip(3); translate([0, 14, 0]) strip(2); }
else if (part == "caps") for (i = [0 : 4]) translate([i * 14, 0, 0]) cap();
else if (part == "light_tube") light_tube();
else if (part == "ports") { port_tube(4); translate([26, 0, 0]) port_tube(12); translate([52, 0, 0]) port_tube(0); }
else if (part == "usb_test") usb_test();
else if (part == "lid_test") face_down() lid_test() whole_lid();
else if (part == "legend_test") face_down() lid_test() legend();
// assembled position, for the collision check
else if (part == "a_lid") whole_lid();
else if (part == "legend_up") legend();
else if (part == "a_keyplate") keyplate();
else if (part == "a_bezel") bezel();
else if (part == "a_oled_bar") oled_bar();
else if (part == "a_sd_bracket") sd_bracket();
else if (part == "a_sd_bar") sd_bar();
else if (part == "a_dogs") for (d = dogs) place_dog(d);
else if (part == "a_base_dog") base_dog_part();
else if (part == "a_strips") strips();
else if (part == "a_caps") caps();
else if (part == "a_tube") tube_part();
else if (part == "a_port") place_port(12);
else mock(part);
