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
back_screw = [10, 32];                 // sixth screw, through the back wall: the FRDM leaves no room for a post in this corner
feet = [[20, 9], [160, 9], [20, 131], [150, 131]]; foot_d = 8;    // rubber feet, in shallow recesses beside the screws: the common 6 and 8 mm domes both fit
root = 1.5;                            // 45 degree flare at the root of posts: a sharp corner is where they snap

/* [Bought parts: measured, or from the board layouts] */
insert = 3.9;                          // hole for a brass M3 insert
insert_l = 9;                          // depth for the 8 mm ones
bz = 6.0;                              // underside of the two green boards
tz = 10;                               // underside of touch board and ladder: the ladder reaches 1 mm over the power board
frdm = [5.65, 85.2, 6.2];              // its front-left mounting hole, and its underside
usb_y = [103.73, 118.85];              // J11 (sound, drive), J10 (programming)
audio = [12.6, 2.9];                   // corners of the two green boards
power = [57, 27.3];
board_screws = [[audio[0] + 3.35, audio[1] + 2.5], [audio[0] + 3.35, audio[1] + 67.3], [power[0] + 2.5, power[1] + 3.35], [power[0] + 67.3, power[1] + 3.35]];
spk = [151, 113.5]; spk_d = 40.0; spk_rim = 2.25; spk_h = 7;      // rim 2 - 2.5 thick
spk_gap = 3.2;                         // lid to the rim's back: leaves 0.7 - 1.2 for the 1.5 foam
window = [29, 122.6];                  // middle of the screen's picture: over the MODE and SOUND buttons
oled_w = 25; oled_l = 27; oled_mid = 13.4;       // screen board; pin edge to the picture's middle: +-1, slide it until centred
oled = [window[0], window[1] - oled_mid];        // middle of its pin edge; pins to the front
sd_x = 142.1; sd_w = 18.2; sd_l = 19.5; sd_slot = 3;                // card module: board (17.7 x 18 - 20), and its metal slot beyond the board
sd_card = 7;                           // card beyond the slot (changes only sd_bracket and sd_bar)
jack = [162.4, 24];                      // aux-in, x and z
port = [92, 26.4]; port_d = 18.4;      // bass hole, x and z

/* [Panel] */
btn_pitch = 22;                        // three columns, 18 - 40 - 62: every button and knob sits on one
pots = [[18, 45.5, "VIBRATO"], [40, 45.5, "CUTOFF"], [18, 69, "VOLUME"], [40, 69, "TUNING"]];
encoder = [62, 122.6];
toggle = [149, 24];                    // speaker switch in the back wall, behind the speaker, x and z: flat of the thread up = lever up = on
enc_tip = 20.5;                        // encoder's metal body to the shaft's tip: 20 - 21 (changes only its knob)
knob_gap = 1.5;                        // its knob hangs this far above the lid: room to push
octave = [18, 21]; menu = [18, 101];   // first button of each row; menu: as far back as the screen's board lets it
plate = [50.4, 18]; plate_w = 126; plate_l = 56; plate_t = 3;     // key plate
key_pitch = 9.2; key_x0 = plate[0] + 7.8;
tray = [46, 168]; tray_y = 9.4;        // stylus tray
wire_x = tray[1] - 2.1;                // the stylus cable's hole: as far from the pen's end as it goes, for a wide bend
pegs = [[134, 44], [139.5, 49.3], [145, 44]];                     // cable posts: 1.6 between them for the 1.5 cable
pads_x = 54.25; pads_y = 74.9; pad_pitch = 24.2;                   // behind the keys: in front of them the stylus hand would rest on the pads
skin = 0.54;                           // plastic between finger and touch pad: 2 layers
pad = [17, 8, 0.15];                   // nickel touch pad
foam = 1.5;                            // double-sided foam tape, uncompressed
pad_boss = 5;
function pad_mid(i) = [pads_x + 10.75 + i * pad_pitch, pads_y + 5.5];

/* [Clamps ("dogs"): one screw, a toe that presses on a board or the speaker; the pad bar clamps the key plate] */
boss_h = 8; dog_t = 3;
dogs = [[129.5, 92.9, 43.8], [171.8, 92.9, 135.3]];               // the speaker's: x, y, direction of the toe
function toes(d) = [[d[2], 11.4, spk_gap]];                       // direction, reach, depth below the lid
board_toes = [[180, 8, plate_t - 0.2], [0, 8, plate_t - 0.2]];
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

module boss(p, h = boss_h, r = root) at([p[0], p[1], LU - h]) { cylinder(d = 9, h = h + 0.1); translate([0, 0, h - r]) cylinder(d1 = 9, d2 = 9 + 2 * r, h = r + 0.1); }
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
    for (i = [0.5 : n - 1.5]) translate([i * btn_pitch, 0, -cage_h - 1]) m2_nut();
}
module m2_nut(open = -20) {                    // hole for an M2x6 screw from 1 mm below, and a side slot for its nut
    cylinder(d = 2.4, h = 5);
    translate([0, 0, 2.2]) linear_extrude(1.9) hull() for (y = [0, open]) translate([0, y]) rotate(30) circle(d = 4.3 / cos(30), $fn = 6);
}
module cap_hole() {                    // stem + 0.25, bevel, groove for the layer seam: tested
    d = cap_d + 0.25;
    translate([0, 0, LU - 1]) cylinder(d = d, h = 5);
    translate([-0.45, d / 2 - 0.1, LU - 1]) cube([0.9, 0.5, 5]);
    translate([0, 0, H - 0.4]) cylinder(d1 = d, d2 = d + 0.9, h = 0.45);
}
module pot_hole() translate([0, 0, LU - 1]) linear_extrude(5) intersection() { circle(d = 7.25); square([9, 6], center = true); }
module in_back() translate([toggle[0], D - H, toggle[1]]) rotate([90, 0, 180]) children();   // a lid feature at the origin, turned into the back wall
module toggle_hole() translate([0, 0, LU - 1]) linear_extrude(5) intersection() { circle(d = 6.25); translate([-5, -3.125]) square([10, 5.6]); }

module tray_shape(g = 0) offset(delta = g) polygon([[-5.7, 1], [-5.7, -4.2], [-2.3, -7.6], [2.3, -7.6], [5.7, -4.2], [5.7, 1]]);
module tray_body(x0, x1, g) translate([x0, tray_y, H]) rotate([90, 0, 90]) linear_extrude(x1 - x0) tray_shape(g);

module grille() rotate(45) for (y = [-16.2 : 3.6 : 16.2]) let (h = sqrt(17.5 * 17.5 - pow(abs(y) + 1, 2)) - 1)
    hull() for (x = [-h, h]) translate([x, y]) circle(d = 2, $fn = 24);

function curve(p) = [for (i = [0 : 24]) let (t = i / 24, u = 1 - t) u * u * u * p[0] + 3 * u * u * t * p[1] + 3 * u * t * t * p[2] + t * t * t * p[3]];
module logo() difference() {           // a shark's fin, 18 tall. Two of the speaker's slot lines, carried on, are its claw marks
    translate([116.5, spk[1] - 9]) scale(18 / 28) translate([-17, 28]) mirror([0, 1])
        polygon(concat(curve([[0, 28], [5.5, 15], [15, 3.6], [33.5, 0]]), curve([[33.5, 0], [25.8, 7.4], [23.6, 17], [29.6, 28]])));
    translate(spk) rotate(45) for (y = [16.2, 19.8]) translate([-60, y - 1]) square([120, 2]);
}
module legend2d() {
    module t(x, y, s, size = 3.1, fat = 0.11, gap = 1.2) translate([x, y]) offset(delta = fat) text(s, size = size, spacing = gap, font = "Liberation Sans", halign = "center", valign = "center");   // strokes >= 0.5: thinner ones are not printed; wide gaps: the black must get in between
    for (p = pots) t(p[0], p[1] - 11.2, p[2], 3, gap = 1.12);
    for (i = [0 : 2]) t(octave[0] + i * btn_pitch / 2, octave[1] - 7.3, ["–", "OCTAVE", "+"][i], gap = 1.02);
    for (i = [0 : 2]) t(menu[0] + i * btn_pitch, menu[1] - 7.3, ["MODE", "SOUND", "SCREEN"][i]);
    t(encoder[0], encoder[1] - 11.5, "MENU");
    logo();
    for (i = [0 : 12]) t(key_x0 + i * key_pitch, plate[1] + 1.6, ["C", "C#", "D", "D#", "E", "F", "F#", "G", "G#", "A", "A#", "B", "C"][i]);
    for (i = [0 : 4]) translate(pad_mid(i)) offset(r = 1.5) square([18.5, 8], center = true);            // touch pads
}
module legend(g = 0) translate([0, 0, H - ink]) linear_extrude(ink) offset(delta = g) legend2d();

wire_z = 33.5;                         // the collar under the cable's hole starts here
module lid() difference() {
    union() {
        translate([0, 0, LU]) linear_extrude(lid_t - 1.2) plan();
        hull() { translate([0, 0, H - 1.21]) linear_extrude(0.01) plan(); translate([0, 0, H - 0.01]) linear_extrude(0.01) inside(1.2); }
        ring(0, wall, split + 0.15, LU + 0.1);                                                     // 0.15: the posts touch first, so the screws never pull on a gap
        intersection() { tray_body(tray[0] - 1.4, tray[1] + 1.4, 1.4); box(0, W, 0, D, 20, H); }
        for (c = cols) boss(c, LU - col_z, c[1] == 77 ? 0.8 : root);                               // the pot beside that one is close
        box(back_screw[0] - 5, back_screw[0] + 4.4, D - wall - 6.8, D - wall - 0.2, 26.5, LU + 0.1);
        at([wire_x, tray_y, wire_z]) cylinder(d = 10, h = H - 7.6 - wire_z);
        for (d = dogs) boss(d);
        boss([oled[0] - oled_x, window[1] + 1.4], boss_h, 0.2);
        box(oled[0] + 18.6, oled[0] + 20.4, window[1] - 3.1, window[1] + 5.9, LU - boss_h - 4.8, LU + 0.1);   // hook for the other end of its bar
        cage(octave, 2); cage(menu, 3);
        for (i = [0.5 : 3.5]) let (p = pad_mid(i)) box(p[0] - 3.3, p[0] + 3.3, p[1] - 4.3, p[1] + 4.3, LU - pad_boss, LU + 0.1);
        at([spk[0], spk[1], LU - 2.4]) cylinder(d = spk_d + 4, h = 2.5);                           // speaker pocket
        box(spk[0] - 9, spk[0] + 9, spk[1] + 19, spk[1] + 23, LU - spk_gap - 1.6, LU + 0.1);                 // and its fixed hook
        at([encoder[0] - 7.9, encoder[1] - 7.9, LU - 4]) cube([15.8, 15.8, 4.1]);                  // encoder body socket
        for (x = [plate[0] + 10, plate[0] + 63, plate[0] + 116]) {                                 // hooks for the key plate's front
            box(x - 7, x + 7, plate[1] - 2, plate[1] - 0.2, LU - plate_t - 2.3, LU + 0.1);
            box(x - 7, x + 7, plate[1] - 1, plate[1] + 1, LU - plate_t - 2.3, LU - plate_t - 0.25);
        }
    }
    ring(1.15, wall + 0.25, split - 0.1, split + 2.6);                                             // the base's tongue
    for (c = cols) at([c[0], c[1], col_z - 0.01]) cylinder(d = insert, h = insert_l);
    for (d = dogs) boss_hole(d);
    translate([back_screw[0], D - wall - 0.1, back_screw[1]]) rotate([90, 0, 0]) cylinder(d = insert, h = 5.6);   // a short insert
    at([101, -1, H]) rotate([-90, 0, 0]) linear_extrude(6.5) polygon([[-13, -1], [13, -1], [13, 0], [7, 4], [-7, 4], [-13, 0]]);   // thumb notch: lifts the stylus out
    boss_hole([oled[0] - oled_x, window[1] + 1.4]);
    tray_body(tray[0], tray[1], 0);
    at([wire_x, tray_y, 0]) { translate([0, 0, 30]) cylinder(d = 4, h = 12); for (k = [[wire_z, 7.4, 4], [H - 7.6 - 1.2, 4, 6.4]]) at([0, 0, k[0] - 0.01]) cylinder(d1 = k[1], d2 = k[2], h = k[0] > 36 ? 1.3 : 1.7); }   // cable: no sharp edge above or below
    box(plate[0] + 2, plate[0] + 124, plate[1] + 6, plate[1] + 50, LU - 1, H + 1);                 // key window, bevelled beside the hand
    hull() for (k = [0, 1]) box(plate[0] + 2 - k, plate[0] + 124 + k, plate[1] + 6 - k, plate[1] + 50 + k, H - 1 + k, H - 0.99 + k);
    box(plate[0] - 0.4, plate[0] + plate_w + 0.4, plate[1] - 0.2, plate[1] + plate_l + 0.4, LU - plate_t, LU);
    for (i = [0 : 4]) let (p = pad_mid(i)) box(p[0] - pad[0] / 2 - 0.2, p[0] + pad[0] / 2 + 0.2, p[1] - 4.3, p[1] + 4.3, LU - 1, H - skin);
    for (i = [0.5 : 3.5]) at([pad_mid(i)[0], pad_mid(i)[1], LU - pad_boss - 1]) m2_nut(5);           // open to the back
    for (i = [0 : 1]) at([octave[0] + i * btn_pitch, octave[1]]) cap_hole();
    for (i = [0 : 2]) at([menu[0] + i * btn_pitch, menu[1]]) cap_hole();
    for (p = pots) at([p[0], p[1]]) pot_hole();
    at([encoder[0], encoder[1], LU - 5]) { cylinder(d = 7.25, h = 10); translate([-6.3, -6.3, 0]) cube([12.6, 12.6, 5]); }
    box(menu[0] - 9, menu[0] + 2 * btn_pitch + 9, oled[1] - 1.1, oled[1] + 2, LU - 12, LU);           // the menu buttons' cage makes room for the screen's board
    wedge(0); at([window[0], window[1], H - 0.01]) linear_extrude(1) square([29.2, 18.2], center = true);
    at([spk[0], spk[1], LU - 5]) {
        hull() for (y = [0, -0.4]) translate([0, y, 0]) cylinder(d = spk_d, h = 5);                // room to tilt it in under the hook
        translate([-25, -11, 0]) cube([12, 22, 5]);                                                // its terminals
        linear_extrude(10) grille();
    }
    if (labels) legend(-0.15);         // the slicer pulls the first layer back by 0.15 against bulging: without this a gap stays round the white
}
module sharps() for (i = [1, 3, 6, 8, 10]) at([key_x0 + i * key_pitch, plate[1] + 50, 0])       // ledges over the back of the five sharps, like black keys: 29 of 44 stays bare
    hull() for (k = [0, 1]) box(-4.1 + k * 0.7, 4.1 - k * 0.7, -15 + k, 2, LU, H - 0.7 * (1 - k));
module lid_extra() {                   // added after the cuts
    sharps();
    box(spk[0] - 9, spk[0] + 9, spk[1] + 18.4, spk[1] + 21, LU - spk_gap - 1.6, LU - spk_gap);   // hook ledge
    box(oled[0] + 16.4, oled[0] + 18.7, window[1] - 3.1, window[1] + 5.9, LU - boss_h - 4.8, LU - boss_h - 3);        // and the screen bar's
    for (x = [tray[0] + 18, tray[1] - 30], s = [-1, 1]) at([x, tray_y + s * 5.75, H - 0.75]) rotate([0, 90, 0]) cylinder(r = 0.6, h = 12, $fn = 4);  // stylus snap
}
module whole_lid() { lid(); lid_extra(); }

// ---------- base ----------
module lip(gap, over, z, l) translate([0, l, 0]) rotate([90, 0, 0]) linear_extrude(l)     // hook over a board's edge at x = 0; 45 degrees underneath, so it prints without support
    polygon([[gap, floor_t - 0.1], [gap, z + 1.7 - gap], [-over, z + 1.7 + over], [-over, z + 3.7 + over], [gap + 1.6, z + 3.7 + over], [gap + 1.6, floor_t - 0.1]]);
module green_board(p, w, d, holes, lips) {     // two corner screws (M2.5x6: holes run into the floor), the cut edge under two lips
    for (h = holes) at([h[0], h[1], floor_t - 0.1]) cylinder(d = 7, h = bz - floor_t + 0.1);
    for (l = lips) if (l[0] > 0) {             // lip on the board's right edge, y from l[1]
        box(p[0] + w - 3, p[0] + w + 2.2, l[1], l[1] + 8, floor_t - 0.1, bz);
        at([p[0] + w, l[1]]) lip(0.6, 0.8, bz, 8);
    } else {                                   // on its back edge, x from l[1]
        box(l[1], l[1] + 8, p[1] + d - 3, p[1] + d + 2.2, floor_t - 0.1, bz);
        at([l[1] + 8, p[1] + d]) rotate(90) lip(0.6, 0.8, bz, 8);
    }
}
module small_board(x0, x1, y0, y1, lip, back) {   // rests on its short edges (no solder there), one end under a lip, the other under the shared dog
    for (x = [x0, x1 - 2]) box(x, x + 2, y0 + 5, y1 - 5, floor_t - 0.1, tz);
    for (r = [[x0, y0 - 1.3], [back, y1 + 0.3]]) box(r[0], x1, r[1], r[1] + 1, floor_t - 0.1, tz + 1.6);   // the back one starts beside the power board
    at([lip < 0 ? x0 : x1, y0]) scale([lip, 1, 1]) { box(0.4, 2, 0, y1 - y0, floor_t - 0.1, tz + 4); translate([0, 6, 0]) lip(0.4, 1.6, tz, y1 - y0 - 12); }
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
        green_board(audio, 36.8, 70, [board_screws[0], board_screws[1]], [[1, 13], [1, 63]]);
        green_board(power, 70, 51.9, [board_screws[2], board_screws[3]], [[0, 63], [0, 108]]);
        small_board(62.6, 92.8, 4.4, 24.4, -1, 62.6);                                              // touch board
        small_board(102.4, 148.4, 2.8, 27.9, 1, 129.5);                                            // ladder
        at(base_dog) { cylinder(d = 9, h = tz + 1.6 + boss_h - plate_t); cylinder(d1 = 9 + 2 * root, d2 = 9, h = floor_t + root); }
        for (p = sd_posts) at(p) cylinder(d = 9, h = sd_top - 0.05);                      // SD bracket
        for (s = [-1, 1]) box(jack[0] + s * 7.4 - 1.1, jack[0] + s * 7.4 + 1.1, D - wall - 11, D - 1, floor_t - 0.1, jack[1] + 3.3);   // aux jack cheeks
        for (p = pegs) at(p) { cylinder(d = 6, h = 11); translate([0, 0, 9]) cylinder(d1 = 6, d2 = 7, h = 1); translate([0, 0, 10]) cylinder(d1 = 7, d2 = 6, h = 1); cylinder(d1 = 6 + 2 * root, d2 = 6, h = floor_t + root); }   // stylus cable: weave it through; the wider heads keep it down
    }
    for (c = cols) at(c) { translate([0, 0, -1]) cylinder(d = 6.4, h = col_z - 3.4 + 1); translate([0, 0, col_z - 3.2]) cylinder(d = 3.4, h = 5); }  // 0.2 skin prints the bridge
    for (x = [0, 112], y = [0, 49]) at([frdm[0] + x, frdm[1] + y, frdm[2] - 5]) cylinder(d = insert, h = 9);
    at([base_dog[0], base_dog[1], tz + 1.6 + boss_h - plate_t - insert_l]) cylinder(d = insert, h = 20);
    for (p = sd_posts) at([p[0], p[1], sd_top - insert_l]) cylinder(d = insert, h = 20);
    for (c = cols) at([c[0], c[1], col_z]) cylinder(d = 9.6, h = H);                               // room for the lid's posts
    for (h = board_screws) at([h[0], h[1], 1.2]) cylinder(d = 2.1, h = 9);
    translate([back_screw[0], D + 1, back_screw[1]]) rotate([90, 0, 0]) cylinder(d = 3.4, h = 9);
    in_back() toggle_hole();
    in_back() translate([0, 9.3, H - 0.6]) linear_extrude(2) offset(delta = 0.15) text("SPEAKER ON", size = 3.4, spacing = 1.12, font = "Liberation Sans", halign = "center", valign = "center");
    for (f = feet) at([f[0], f[1], -0.01]) cylinder(d = foot_d + 0.6, h = 0.3);                    // keeps the feet from creeping sideways
    box(2.4, 5.2, D - 5.6, D - wall, frdm[2] - 0.2, frdm[2] + 2);                                  // room for the FRDM's square corner
    for (y = usb_y) usb_hole(y);
    translate([jack[0], D + 1, jack[1]]) rotate([90, 0, 0]) cylinder(d = 6.25, h = 9);
    box(jack[0] - 6.3, jack[0] + 6.3, D - 9, D - 1.2, jack[1] - 6.3, jack[1] + 3.3);
    translate([port[0], D + 1, port[1]]) rotate([90, 0, 0]) cylinder(d = port_d, h = 9);
    translate([sd_x, D - wall - 1, sd_z]) rotate([-90, 0, 0]) linear_extrude(9) { square([13.4, 2.4], center = true); circle(d = 9); }   // card + fingertips
}

// ---------- small parts ----------
sd_z = 9.2;                            // the card's middle
sd_y = D + 0.5 - sd_card - sd_slot;    // the board's back edge: the card ends 0.5 outside the wall
sd_top = sd_z + 2.6;                   // and its upper face
sd_posts = [[sd_x - 11.5, 104], [sd_x + 11.5, 104]];
module sd_bracket() {                  // the metal slot lies on a table: pushing or pulling the card loads this, not the pins
    w = sd_w / 2; end = D - wall - 0.2; front = sd_posts[0][1] + 4.7;
    box(sd_x - w - 1.6, sd_x + w + 1.6, front, end, floor_t, 4.2);
    box(sd_x - 6.8, sd_x + 6.8, front - 5, front + 1, floor_t, 4.2);                               // tongue between the posts
    box(sd_x - 6, sd_x + 6, sd_y - 11, end, 4, sd_z - 1);                                          // table
    for (s = [-1, 1]) box(sd_x + s * (w + 0.8) - 0.8, sd_x + s * (w + 0.8) + 0.8, sd_y - sd_l + 4, end, 4, sd_top);   // side walls
    difference() {                                                                                 // takes the pull, and closes the finger notch: the speaker needs an airtight case
        box(sd_x - w - 1, sd_x + w + 1, sd_y + sd_slot + 0.15, end, 4, sd_z + 5);
        box(sd_x - 6.5, sd_x + 6.5, 0, D, sd_z - 0.8, sd_z + 0.8);
    }
}
module sd_bar() difference() {         // presses the board down behind its plugs; its lip in front of the board takes the push
    y0 = sd_y - sd_l; y = sd_posts[0][1];
    union() {
        hull() for (p = sd_posts, d = [-1.5, 1.5]) at([p[0], p[1] + d, sd_top]) cylinder(d = 9, h = 3);
        for (s = [-1, 1]) box(sd_x + s * 9.7 - 1.6, sd_x + s * 9.7 + 1.6, y, y0 + 11, sd_top, sd_top + 3);
        box(sd_x - 11.3, sd_x + 11.3, y0 + 7, y0 + 11, sd_top, sd_top + 3);
        hull() { box(sd_x - 7, sd_x + 7, y, y0 - 2, sd_top, sd_top + 3); box(sd_x - 7, sd_x + 7, y0 - 3, y0 - 0.1, sd_top - 1.5, sd_top); }
    }
    for (p = sd_posts) hull() for (d = [-2, 2]) at([p[0], p[1] + d, 0]) cylinder(d = 3.4, h = 30);   // slides to fit the board
}
module dog(toes) difference() {        // flat side out; 0.2 of squeeze
    union() {
        cylinder(d = 10, h = dog_t);
        for (t = toes) rotate(t[0]) { translate([0, -4, 0]) cube([t[1], 8, dog_t]); translate([t[1] - 2.2, -4, 0]) cube([2.2, 8, dog_t + boss_h - t[2]]); }
    }
    translate([0, 0, -1]) cylinder(d = 3.4, h = 20);
}
module place_dog(d) at([d[0], d[1], LU - boss_h - dog_t]) dog(toes(d));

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
    box(oled[0] - 12.8, oled[0] + 12.8, oled[1] + 4.5, oled[1] + 26, LU - 5, LU - 0.05);           // glass, with room to slide
    box(oled[0] - 6.5, oled[0] + 6.5, oled[1] - 1, oled[1] + 5, LU - 5, LU - 0.1);                 // pin solder
    at([window[0], window[1], LU - 1]) linear_extrude(1.6) square([23.2, 12.4], center = true);
    hull() { at([window[0], window[1], LU + 0.5]) linear_extrude(0.01) square([23.2, 12.4], center = true);
             at([window[0], window[1], H]) linear_extrude(0.01) square([26.4, 15.6], center = true); }
}
oled_x = 21.6;                         // its screw, on the left; the right end sits under a hook
module oled_bar() difference() {
    union() {
        box(oled[0] - 26, oled[0] + 18.3, window[1] - 2.8, window[1] + 5.6, LU - boss_h - 3, LU - boss_h);
        for (s = [-1, 1]) box(oled[0] + s * 10.8 - 1.4, oled[0] + s * 10.8 + 1.4, window[1] - 2.6, window[1] + 5.4, LU - boss_h - 0.1, LU - 1.5 - 1.2 + 0.15);
    }
    at([oled[0] - oled_x, window[1] + 1.4, 0]) cylinder(d = 3.4, h = H);
}
module strip(n) difference() {                 // holds the buttons up in their cage
    translate([-body / 2 + 0.3, -5.25, 0]) cube([(n - 1) * btn_pitch + body - 0.6, 10.5, 2.4]);
    for (i = [0.5 : n - 1.5]) translate([i * btn_pitch, 0, -1]) cylinder(d = 2.4, h = 9);
}
module pad_bar() difference() {        // presses the 5 touch pads flat against the lid, through foam tape, and holds the key plate's back edge
    x0 = pad_mid(0)[0] - 8.3; x1 = pad_mid(4)[0] + 8.3; y = pad_mid(0)[1]; edge = plate[1] + plate_l;
    union() {
        box(x0, x1, edge - 2.2, y + 5.6, LU - pad_boss - 2.4, LU - pad_boss);
        box(x0, x1, edge - 2.2, edge - 0.1, LU - pad_boss - 0.1, LU - plate_t + 0.2);              // 0.2 of squeeze
        for (i = [0 : 4]) let (p = pad_mid(i)) box(p[0] - 8.3, p[0] + 8.3, p[1] - 4, p[1] + 4, LU - pad_boss - 0.1, H - skin - pad[2] - foam * 0.75);
    }
    for (i = [0 : 4]) let (p = pad_mid(i)) box(p[0] - 2.5, p[0] + 2.5, p[1] - 9, p[1] + 2.6, LU - 20, H);   // solder joint and wire
    for (i = [0.5 : 3.5]) at([pad_mid(i)[0], pad_mid(i)[1], 0]) cylinder(d = 2.4, h = H);
}
module cap() {
    cylinder(d = 10.8, h = 1.2);
    cylinder(d = cap_d, h = 5); translate([0, 0, 5]) cylinder(d1 = cap_d, d2 = cap_d - 1.2, h = 0.6);
}
module knob(d, flat, n) difference() { // for the encoder's D-shaped shaft; n notches tell the test sizes apart
    tip = enc_tip - lid_t - knob_gap; h = tip + 1.6;
    union() { cylinder(d = 16, h = 3); translate([0, 0, 3]) cylinder(d1 = 16, d2 = 12, h = 2); cylinder(d = 12, h = h - 0.6); translate([0, 0, h - 0.6]) cylinder(d1 = 12, d2 = 10.8, h = 0.6); }
    for (a = [0 : 30 : 330]) rotate(a) translate([6.5, 0, 5.4]) cylinder(d = 2, h = 20, $fn = 16);
    translate([0, 0, -1]) cylinder(d = 13, h = 3.6);                       // nut
    translate([0, 0, 2.59]) cylinder(d1 = 13, d2 = 7.8, h = 2.6); cylinder(d = 7.8, h = 8);   // thread
    cylinder(d = d + 0.25, h = tip - 5);                                   // round part of the shaft
    intersection() { cylinder(d = d, h = tip); translate([-5, -d / 2, 0]) cube([10, flat, 40]); }
    for (i = [1 : n]) rotate(i * 25) translate([6.4, 0, -0.1]) cylinder(d = 1.2, h = 0.9, $fn = 16);
}
module port_grille() {                 // dust cover for the open hole
    difference() {
        union() { cylinder(d = port_d + 3.6, h = 1.2); cylinder(d = port_d - 0.4, h = 5); for (a = [0, 120, 240]) rotate(a) translate([port_d / 2 - 0.4, -0.5, 1.2]) cube([0.6, 1, 3.5]); }
        translate([0, 0, 1.6]) cylinder(d = port_d - 2.4, h = 9);
        intersection() { translate([0, 0, -1]) cylinder(d = port_d - 2.4, h = 9); for (y = [-7.2 : 3.6 : 7.2]) translate([-15, y - 1.2, -1]) cube([30, 2.4, 9]); }
    }
}
module port_tube(l) difference() {             // l = 0: closed. Pushed in from outside, swapped by ear
    union() {
        cylinder(d = port_d + 3.6, h = 1.2); cylinder(d = port_d - 0.4, h = max(l, 6));
        for (a = [0, 120, 240]) rotate(a) translate([port_d / 2 - 0.4, -0.5, 1.2]) cube([0.6, 1, 4]);   // crush ribs
    }
    if (l > 0) { translate([0, 0, -1]) cylinder(d = port_d - 3.4, h = 60); translate([0, 0, -0.01]) cylinder(d1 = port_d - 1, d2 = port_d - 3.4, h = 1.2); }
    else translate([0, 0, 1.2]) cylinder(d = port_d - 3.4, h = 60);
}
module place_port() translate([port[0], D + 1.2, port[1]]) rotate([90, 0, 0]) port_grille();
module lid_test() intersection() {     // pieces of the real lid: a corner, encoder, touch pad, speaker hook, stylus tray with key plate hook
    children(); union() { box(0, 50, 0, 54, 0, H); box(73, 107, 70, 88, LU - 6, H);
        box(50, 74, 113, 132.4, LU - 6, H); box(138, 164, 122, 136.8, LU - 6, H);
        box(106, 120.4, -1, 26, 30, H); }
}
module jack_cover() {                  // closes the socket hole until a socket goes in
    cylinder(d = 9, h = 1);
    cylinder(d = 5.8, h = 3.4);
    for (a = [0, 120, 240]) rotate(a) translate([2.6, -0.5, 1]) cube([0.65, 1, 2.4]);                  // crush ribs
}
module place_jack_cover() translate([jack[0], D + 1, jack[1]]) rotate([90, 0, 0]) jack_cover();
module usb_test() intersection() { base(); union() { box(-1, 14, 96, 127, -1, 16); box(128, 151, 38, 55.4, -1, 16); box(133, 161, 129, D + 1, -1, split - 0.2); box(-1, 22, -1, 14, -1, 41); } }        // USB openings, cable posts, the switch and the card slot, and a corner that must close on lid_test's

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
module m_touch() at([62.6, 4.4, tz]) { cube([30.2, 20, 1.6]); for (q = [[1.1, 29.1, 1.1], [9.6, 22.3, 18.9]]) { plug(q[0], q[1], q[2], q[2], 4.1); box(q[0] - 1, q[1] + 1, q[2] - 1, q[2] + 1, -2, 0); } }
module m_ladder() at([102.4, 2.8, tz]) { cube([46, 25, 1.6]); plug(5, 38, 5.8, 5.8, 4.1); translate([5, 4, -2]) cube([36, 13, 2]); }
module m_sd() { box(sd_x - 8.5, sd_x + 8.5, sd_y - sd_l, sd_y, sd_z + 1, sd_z + 2.6);
    box(sd_x - 7, sd_x + 7, sd_y - 11, sd_y + sd_slot, sd_z - 0.95, sd_z + 1); box(sd_x - 5.5, sd_x + 5.5, sd_y, D + 0.5, sd_z - 0.4, sd_z + 0.4);
    plug(sd_x - 6.35, sd_x + 6.35, sd_y - sd_l + 1.3, sd_y - sd_l + 1.3, sd_z + 5); box(sd_x - 7, sd_x + 7, sd_y - sd_l + 0.4, sd_y - sd_l + 2.4, sd_z - 1, sd_z + 1); }
module m_pots() for (p = pots) at([p[0], p[1], 0]) { translate([0, 0, LU - 10]) cylinder(d = 16.6, h = 9.9); box(-8, 8, -15, 0, LU - 7, LU - 0.1); translate([0, 0, LU - 1]) cylinder(d = 5.9, h = 10); }
module m_knobs() for (p = pots) at([p[0], p[1], H + 1]) { cylinder(d = 16, h = 3); cylinder(d = 11, h = 14); }
module m_encoder() at([encoder[0], encoder[1], LU]) { translate([-6, -6, -6.6]) cube([12, 12, 6.5]); translate([-9.5, -12, -8.2]) cube([26, 19, 1.6]);
    translate([16.5, -7, -10]) cube([22, 13, 5]); translate([0, 0, -1]) cylinder(d = 6.8, h = 8); translate([0, 0, lid_t]) cylinder(d = 11.5, h = 2.5); cylinder(d = 6, h = enc_tip - 5); intersection() { cylinder(d = 6, h = enc_tip); translate([-5, -3, 0]) cube([10, 4.5, 40]); } }
module m_toggle() in_back() at([0, 0, LU - 0.2]) { translate([-4, -6.8, -18]) cube([8, 13.6, 17.9]); translate([0, -0.3, 0]) cylinder(d = 5, h = 7); translate([0, 0, 7]) rotate([-12, 0, 0]) cylinder(d = 3, h = 9); }
module m_oled() at([oled[0], oled[1], LU - 1.5]) { translate([-oled_w / 2, 0, -1.2]) cube([oled_w, oled_l, 1.15]); translate([-12.35, 6.3, -0.1]) cube([24.7, 16.9, 1.4]);
    translate([-5.1, 0.3, -3.7]) cube([10.2, 2.54, 2.5]); translate([-5.1, 0.3, -17.8]) cube([10.2, 2.54, 14]); }
module m_speaker() at([spk[0], spk[1], LU - spk_gap + spk_rim]) { translate([0, 0, -spk_rim]) cylinder(d = spk_d - 0.2, h = spk_rim); translate([0, 0, -spk_h]) cylinder(d = 32, h = spk_h - 1); }
module m_buttons() for (b = [[octave, 2], [menu, 3]], i = [0 : b[1] - 1]) at([b[0][0] + i * btn_pitch, b[0][1], LU - 9.4]) {
    translate([-6, -6, 0]) cube([12, 12, body_h - 0.02]); cylinder(d = 6.8, h = btn_h); for (s = [-1, 1]) translate([-3, s * 6.25 - 0.2, -3.5]) cube([6, 0.4, 4.5]); }
module m_pads() for (i = [0 : 4]) let (p = pad_mid(i)) { box(p[0] - 8.5, p[0] + 8.5, p[1] - 4, p[1] + 4, H - skin - pad[2], H - skin - 0.01); box(p[0] - 2, p[0] + 2, p[1] - 2, p[1] + 2, H - skin - 2, H - skin - 0.1); }
module m_jack() at([jack[0], 0, jack[1]]) { box(-6, 6, D - 1.2 - 14, D - 1.25, -3, 3); translate([0, D + 3, 0]) rotate([90, 0, 0]) cylinder(d = 5.9, h = 6); }
module m_keys() for (i = [0 : 12]) at([key_x0 + i * key_pitch - 4, plate[1] + 3, LU - 0.2]) cube([8, 50, 0.19]);
module m_stylus() translate([tray[0] + 0.6, tray_y, H - 1.9]) rotate([0, 90, 0]) { cylinder(d1 = 5.4, d2 = 11, h = 12.5); translate([0, 0, 12.5]) cylinder(d = 11, h = 95); translate([0, 0, 107.5]) cylinder(d = 10.8, h = 4); }

mocks = ["frdm", "frdm_plugs", "audio", "audio_plugs", "power", "power_plugs", "touch", "ladder", "sd", "pots", "encoder", "toggle", "oled", "speaker", "buttons", "jack", "pads", "keys", "stylus", "knobs"];
module mock(n) {
    if (n == "frdm") m_frdm(); if (n == "frdm_plugs") m_frdm_plugs(); if (n == "audio") m_audio(); if (n == "audio_plugs") m_audio_plugs();
    if (n == "power") m_power(); if (n == "power_plugs") m_power_plugs(); if (n == "touch") m_touch(); if (n == "ladder") m_ladder(); if (n == "sd") m_sd();
    if (n == "pots") m_pots(); if (n == "encoder") m_encoder(); if (n == "toggle") m_toggle(); if (n == "oled") m_oled(); if (n == "speaker") m_speaker();
    if (n == "buttons") m_buttons(); if (n == "jack") m_jack(); if (n == "pads") m_pads(); if (n == "keys") m_keys(); if (n == "stylus") m_stylus(); if (n == "knobs") m_knobs();
}
module strips() { at([octave[0], octave[1], LU - 11.8]) strip(2); at([menu[0], menu[1], LU - 11.8]) strip(3); }
module caps() for (b = [[octave, 2], [menu, 3]], i = [0 : b[1] - 1]) at([b[0][0] + i * btn_pitch, b[0][1], LU - 1.4]) cap();
module base_dog_part() at([base_dog[0], base_dog[1], tz + 1.6 + 5 + dog_t]) mirror([0, 0, 1]) dog(board_toes);

BLACK = "#2b2b2e"; WHITE = "#f2f0ea"; GREEN = "#1D9E75"; ORANGE = "#e8743b"; STEEL = "#c9c9c4"; DARK = "#55555a";
module assembly() {
    color("#4a4a50") { base(); sd_bracket(); sd_bar(); base_dog_part(); place_port(); }
    if (show_parts) {
        color(GREEN) { mock("frdm"); mock("audio"); mock("power"); mock("touch"); mock("ladder"); mock("sd"); }
        color(DARK) { mock("frdm_plugs"); mock("audio_plugs"); mock("power_plugs"); place_jack_cover(); }
    }
    translate([0, 0, lift]) {
        color(BLACK, lid_a) { whole_lid(); bezel(); }
        color(WHITE) legend();
        color(BLACK) keyplate();
        color(STEEL) { mock("keys"); mock("toggle"); }
        if (show_parts) color(DARK) { mock("pots"); mock("encoder"); mock("oled"); mock("speaker"); mock("buttons"); }
        color("#4a4a50") { strips(); oled_bar(); pad_bar(); for (d = dogs) place_dog(d); }
        color(WHITE) { mock("knobs"); at([encoder[0], encoder[1], H + knob_gap]) knob(6.25, 4.75, 2); }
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
else if (part == "sd_bar") translate([0, D, sd_top + 3]) rotate([180, 0, 0]) sd_bar();
else if (part == "dogs") { for (i = [0 : len(dogs) - 1]) translate([i * 24, 0, 0]) dog(toes(dogs[i])); translate([0, 24, 0]) dog(board_toes); }
else if (part == "strips") { strip(3); translate([0, 14, 0]) strip(2); }
else if (part == "pad_bar") translate([-pads_x, -pads_y, -(LU - pad_boss - 2.4)]) pad_bar();
else if (part == "pad_bar_test") translate([-73, -pads_y, -(LU - pad_boss - 2.4)]) intersection() { pad_bar(); box(73, 105.4, 0, D, 0, H); }
else if (part == "caps") for (i = [0 : 4]) translate([i * 14, 0, 0]) cap();
else if (part == "knobs3") for (k = [[6.1, 4.6, 1], [6.25, 4.75, 2], [6.25, 4.25, 3]]) translate([k[2] * 20, 0, enc_tip - lid_t - knob_gap + 1.6]) mirror([0, 0, 1]) knob(k[0], k[1], k[2]);   // three fits: keep the snug one
else if (part == "ports") { port_tube(6); translate([26, 0, 0]) port_grille(); translate([52, 0, 0]) port_tube(0); translate([73, 0, 0]) jack_cover(); }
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
else if (part == "a_pad_bar") pad_bar();
else if (part == "a_jack_cover") place_jack_cover();
else if (part == "a_caps") caps();
else if (part == "a_knob") at([encoder[0], encoder[1], H + knob_gap]) knob(6.25, 4.75, 2);
else if (part == "a_port") place_port();
else mock(part);
