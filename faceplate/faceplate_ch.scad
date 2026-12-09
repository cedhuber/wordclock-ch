// Swiss German faceplate for the 12 x 11 word clock (johniak/word-clock hardware).
//
// Two parts for a multi-colour print (e.g. Bambu AMS):
//   part = "diffuser": thin full-size base layer in white/translucent filament (printed first, faces the viewer)
//   part = "mask":     black body with the letters cut out, sits on top of the diffuser
//   part = "both":     preview
// Because the diffuser holds everything together, closed letters (A, B, Ö ...) need no stencil bridges.
//
// IMPORTANT: outer size, screw holes and the LED pitch must match the original
// johniak front plate / back plate. Check them against the original file before printing.

part = "both"; // [both, diffuser, mask]

// LED strip with 74 LEDs per metre -> 13.51 mm between LEDs.
pitch_x = 1000 / 74;
pitch_y = 1000 / 74;

cols = 12;
rows = 11;

border = 10;            // frame around the letter field (mm)
diffuser_thickness = 0.6;
mask_thickness = 2.4;
letter_size = 8.5;      // cap height-ish (mm)
font = "DejaVu Sans:style=Bold"; // must contain Ä Ö Ü
dot_diameter = 3;
face_down = true;       // print with the diffuser (front face) on the bed: layout is mirrored so it reads correctly from the front

grid = [
    "ESKISCHAFÜFT",
    "ZÄHBVIERTELQ",
    "ZWÄNZGXVORAB",
    "HALBIXEISDRÜ",
    "ZWÖIPVIERIMK",
    "FÜFIASÄCHSIL",
    "SIBNIOACHTIZ",
    "NÜNIGZÄHNITE",
    "ELFIRZWÖLFIN",
    "MORGEKAABIGS",
    "TICK····TACK",
];

width = cols * pitch_x + 2 * border;
height = rows * pitch_y + 2 * border;

function cell_center(c, r) = [border + (c + 0.5) * pitch_x, height - border - (r + 0.5) * pitch_y];

module letters(h)
{
    for (r = [0 : rows - 1], c = [0 : cols - 1])
    {
        ch = grid[r][c];
        translate(concat(cell_center(c, r), [0]))
            linear_extrude(h)
                    if (ch == "·")
                        circle(d = dot_diameter, $fn = 32);
                    else
                        text(ch, size = letter_size, font = font, halign = "center", valign = "center");
    }
}

module diffuser()
{
    cube([width, height, diffuser_thickness]);
}

module mask()
{
    translate([0, 0, diffuser_thickness])
        difference()
        {
            cube([width, height, mask_thickness]);
            translate([0, 0, -1]) letters(mask_thickness + 2);
        }
}

module plate()
{
    if (part == "diffuser" || part == "both") color("white") diffuser();
    if (part == "mask" || part == "both") color("black") mask();
}

if (face_down)
    translate([width, 0, 0]) mirror([1, 0, 0]) plate();
else
    plate();
