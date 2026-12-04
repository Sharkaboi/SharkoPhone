// Enclosure concept (DECISIONS D25): where every part sits, at true size.
// Boxes and cylinders only; the real case is modelled later. Units mm.
// x = left to right, y = front (player) to back, z = up.
// Render the images: sh render.sh
explode = 0;          // 0 = assembled, 1 = lid and key plate lifted
lid_a   = 1;          // lid opacity

W = 180; D = 140; H = 45; LID = 2.2; LT = H - LID;   // LT = lid underside

CASE = "#B4B2A9"; BOARD = "#1D9E75"; AUDIO = "#D85A30";
CTRL = "#7F77DD"; KEY = "#EF9F27"; DARK = "#5F5E5A";

module b(x, y, z, w, d, h, c, a = 1) color(c, a) translate([x, y, z]) cube([w, d, h]);
module c(x, y, z, dia, h, col, a = 1) color(col, a) translate([x, y, z]) cylinder(d = dia, h = h, $fn = 48);

// Base tray: floor, walls, boards and modules
b(0, 0, 0, W, D, 2, CASE);
for (w = [[0, 0, W, 2.5], [0, D - 2.5, W, 2.5], [0, 0, 2.5, D], [W - 2.5, 0, 2.5, D]])
    b(w[0], w[1], 0, w[2], w[3], LT, CASE, 0.25);
b(2.5, 82.5, 2, 118, 55, 15, BOARD);                     // FRDM-MCXN236
b(0, 100, 7, 2.8, 9, 3.6, DARK); b(0, 114, 7, 2.8, 9, 3.6, DARK);   // USB-C J10, J11
b(3, 4, 4, 45, 78, 1.6, BOARD);                           // audio board
b(10, 6, 5.6, 30, 50, 17.4, AUDIO);                       // DAC
b(15, 57, 5.6, 20, 25, 17.4, AUDIO);                      // amp
b(55, 34, 4, 66, 48, 11, BOARD);                          // power + stylus board
b(125, 36, 2, 47, 44, 6, DARK, 0.35);                     // stored stylus cable
b(56, 4, 2, 35, 20, 15, BOARD);                           // MPR121
b(96, 4, 2, 40, 18, 12, BOARD);                           // ladder
b(125, 117, 2, 20, 20, 15, BOARD);                        // micro-SD module
b(129.5, D - 2.5, 9, 11, 6, 1, DARK);                     // SD card
b(160, 126, 18, 8, 12, 8, CTRL);                          // aux-in jack

// Lid: frame around the key window, then everything mounted on it
translate([0, 0, 85 * explode]) {
    for (p = [[0, 0, 53.5, D], [175.5, 0, W - 175.5, D], [53.5, 0, 122, 39], [53.5, 83, 122, D - 83]])
        b(p[0], p[1], LT, p[2], p[3], LID, CASE, lid_a);
    b(55, 4, H - 0.6, 117, 10, 0.7, DARK);                // stylus tray
    b(172, 6, H - 0.4, 4, 6, 0.5, DARK);                  // cable grommet
    color(DARK) translate([70.5, 9, H + 4.5]) rotate([0, 90, 0]) cylinder(d = 9, h = 95, $fn = 32);   // stylus
    for (i = [0 : 4]) b(55.5 + i * 24.2, 19, LT - 0.6, 21.5, 11, 0.6, KEY);   // touch pads under the skin
    b(2.5, 5, 26, 45, 18, 16.8, CTRL, 0.6);               // octave cage
    for (x = [18, 32]) c(x, 14, LT, 8.5, 4.4 + LID, CTRL);
    for (k = [[15, 40], [35, 40], [15, 62], [35, 62]]) {  // cutoff, vibrato, volume, tuning
        c(k[0], k[1], LT - 10, 16, 10, CTRL, 0.8);
        c(k[0], k[1], H, 15, 12, CTRL);
    }
    b(2.5, 92, 26, 45, 18, 16.8, CTRL, 0.6);              // menu cage
    for (x = [11, 25, 39]) c(x, 101, LT, 8.5, 4.4 + LID, CTRL);
    b(11.5, 110, 34, 27, 27, 8.8, BOARD);                 // OLED module
    b(13, 118, H, 24, 13, 0.3, DARK);                     // OLED window
    c(48, 134, LT, 3, LID + 0.5, CTRL);                   // LED light pipe
    b(44, 112, 24, 32, 19, 9, BOARD);                     // KY-040 board
    b(54, 116, 33, 12, 12, LT - 33, CTRL);
    c(60, 122, H, 15, 12, CTRL);                          // menu encoder
    b(112, 113, 31, 12, 10, LT - 31, CTRL);               // speaker toggle
    c(118, 118, H, 3, 8, CTRL);
    c(150, 114, 30, 40, LT - 30, AUDIO);                  // speaker
    c(150, 114, H, 44, 0.3, DARK);                        // grille
}

// Key plate with the 13 keys, under the lid window
translate([0, 0, 42 * explode]) {
    b(51.5, 33, LT - 3, 126, 56, 3, CASE);
    for (i = [0 : 12]) b(55.5 + i * 9.2, 36, LT, 8, 50, 0.5, KEY);
}
