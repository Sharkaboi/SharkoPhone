// One tool for the nickel strip (WORKSHOP, Nickel keys): takes the curl out, cuts keys (50 mm) and touch pads
// (17 mm) to length, marks where the wire goes. Units mm. Print flat, no supports.
part = "both";                   // tool | cap | both (as printed) | closed (cap on)
$fn = 64;
L = 96; pitch = 12; r = 4;                       // posts
push = [4, 2.6, 1.7, 1.1, 0.7, 0.45, 0.3];       // how far each post bends the strip: a lot at first, then less and less
key = 49.7; pad = 17; w = 8.4;                   // a touch short of 50: the pocket is 50.5
floor_z = 6; wall_z = 7.2;

top = 11.6;                                      // just above the strip standing on edge
line = 34;                                       // the straight way through
function post(i) = [6 + i * pitch, line + (i % 2 ? -1 : 1) * (push[i] - r)];
module tool() {
cube([L, 46, 3]);
for (i = [0 : 6]) translate(post(i)) { cylinder(r = r, h = top); cylinder(d = 5, h = top + 3.4); }   // weave the strip through, on edge
difference() {                                   // exit guide: keeps the pull straight, or the last post bends the strip again
    translate([83.5, line - 4, 0]) cube([L - 83.5, 8, top]);
    translate([80, line - 0.5, 3]) cube([20, 1, 20]);
    translate([83.4, line, 3]) linear_extrude(20) polygon([[0, -1.8], [0, 1.8], [3, 0.4], [3, -0.4]]);
}
difference() {
    translate([0, 0, 0]) cube([L, w + 6, 10]);
    translate([-1, 3, floor_z]) cube([key + 1, w, 9]);                       // the strip lies here against the stop;
    translate([L - pad, 3, floor_z]) cube([pad + 1, w, 9]);                  // cut along the tool's end face
    for (x = [[-1, key + 1], [L - pad, pad + 1]]) translate([x[0], -1, wall_z]) cube([x[1], w + 9, 9]);
    for (x = [key - 3, L - pad / 2]) translate([x - 0.6, -1, floor_z - 0.01]) cube([1.2, w + 9, 9]);   // solder here
    translate([(key + L - pad) / 2, w / 2 + 3, 9.4]) linear_extrude(1) offset(delta = 0.1) text("50 | 17", size = 5, font = "Liberation Sans", halign = "center", valign = "center");
}
}
module cap() difference() {                      // goes on after the strip: it can't climb out, and the posts can't lean
    translate([0.5, 23.5, 0]) cube([L - 1, 22, 3]);
    for (i = [0 : 6]) translate([post(i)[0], post(i)[1], -1]) cylinder(d = 5.4, h = 9);
    translate([L / 2, 23.5, -1]) cylinder(d = 14, h = 9);                                            // finger notch
}
if (part != "cap") tool();
if (part == "cap" || part == "both") translate([0, part == "cap" ? 0 : 26, 0]) cap();
if (part == "closed") translate([0, 0, top]) cap();
