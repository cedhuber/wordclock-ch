"""
Stand with NodeMCU box for the 12-screw variant.

A bracket is screwed to the 4 bottom screws of the clock (through the back plate into the
faceplate posts, M3 x 16-20 mm). The clock leans back by TILT degrees. Behind it a base plate
stands on the table and carries a box for the NodeMCU with an opening for the micro USB port
(facing backwards) and a slot for the LED cables. The lid is screwed on with 2 M3 screws.

  python build_stand.py print/mit-12-schrauben/fuss/
"""
import math
import sys
from pathlib import Path

import numpy as np
import shapely
import trimesh

import build_faceplate as fp

TILT = 8.0                          # degrees the clock leans back
HALF_X = 86.6                       # corner holes of the back plate, from its centre
SCREW_X = (-HALF_X, -HALF_X / 3, HALF_X / 3, HALF_X)
SCREW_Z = 89.305 - 82.35            # bottom holes above the bottom edge of the clock
BRACKET_W, BRACKET_H, T = 184.0, 26.0, 3.0
BASE_DEPTH = 85.0
HOLE = 3.4

# NodeMCU (LoLin v3 is 58 x 31 mm, Amica v2 49 x 26 mm; both fit, the board rests on ledges)
BOARD_L, BOARD_W = 58.5, 31.5
BOX_WALL, BOX_H = 2.0, 24.0         # inner height
LEDGE_Z, LEDGE_W = 9.0, 2.0         # board rests on ledges this high (room for header pins)
USB_W, USB_H = 12.0, 8.0


def M(mesh):
    return fp.to_manifold(mesh)


def box(x0, y0, z0, x1, y1, z1):
    return trimesh.creation.box(bounds=[[x0, y0, z0], [x1, y1, z1]])


def cyl_y(x, z, d, y0, y1):
    c = trimesh.creation.cylinder(radius=d / 2, height=y1 - y0, sections=64)
    c.apply_transform(trimesh.transformations.rotation_matrix(math.pi / 2, [1, 0, 0]))
    c.apply_translation([x, (y0 + y1) / 2, z])
    return c


def cyl_z(x, y, d, z0, z1):
    c = trimesh.creation.cylinder(radius=d / 2, height=z1 - z0, sections=64)
    c.apply_translation([x, y, (z0 + z1) / 2])
    return c


def bracket():
    """In the clock frame: x along the clock, y backwards from the back plate, z up the clock."""
    b = M(box(-BRACKET_W / 2, 0, 0, BRACKET_W / 2, T, BRACKET_H))
    for x in SCREW_X:
        b = b - M(cyl_y(x, SCREW_Z, HOLE, -1, T + 1))
    # tilt: the top of the clock goes backwards (+y)
    rot = trimesh.transformations.rotation_matrix(math.radians(-TILT), [1, 0, 0])
    m = fp.to_trimesh(b)
    m.apply_transform(rot)
    return m


def main(out):
    out = Path(out)
    out.mkdir(parents=True, exist_ok=True)
    br = bracket()
    floor = br.bounds[0][2]
    br.apply_translation([0, 0, -floor])          # lowest point of the bracket on the table
    tan = math.tan(math.radians(TILT))
    y_back = T * math.cos(math.radians(TILT))       # bracket back side at table height

    part = M(br)
    base_y0 = br.bounds[0][1]
    part = part + M(box(-BRACKET_W / 2, base_y0, 0, BRACKET_W / 2, y_back + BASE_DEPTH, T))

    # gussets between bracket and base
    for x in (-75.0, -35.0, 35.0, 75.0):
        h = 20.0
        y0 = y_back + T * tan - 0.5
        tri = shapely.Polygon([(y0, T - 0.1), (y0 + h * tan, T + h), (y0 + 35, T - 0.1)])
        g = trimesh.creation.extrude_polygon(tri, 3.0)   # extruded along z, polygon in (y, z)
        g.apply_transform(np.array([[0, 0, 1, 0], [1, 0, 0, 0], [0, 1, 0, 0], [0, 0, 0, 1]], float))
        g.apply_translation([x - 1.5, 0, 0])
        part = part + M(g)

    # NodeMCU box on the base, long side front to back, USB at the back
    iw, il = BOARD_W + 1.0, BOARD_L + 1.5
    bx0, by0 = -iw / 2 - BOX_WALL, y_back + 38.0 - 0  # behind the gussets
    by0 = y_back + BASE_DEPTH - il - 2 * BOX_WALL
    bx1, by1 = iw / 2 + BOX_WALL, by0 + il + 2 * BOX_WALL
    shell = M(box(bx0, by0, 0, bx1, by1, T + BOX_H)) - M(box(-iw / 2, by0 + BOX_WALL, T, iw / 2, by1 - BOX_WALL, T + BOX_H + 1))
    # ledges for the board
    for sx in (-1, 1):
        x0 = sx * iw / 2 - (LEDGE_W if sx > 0 else 0)
        shell = shell + M(box(min(x0, x0 + LEDGE_W), by0 + BOX_WALL, T, max(x0, x0 + LEDGE_W), by1 - BOX_WALL, T + LEDGE_Z))
    # micro USB opening in the back wall, centred, just above the board
    zb = T + LEDGE_Z
    shell = shell - M(box(-USB_W / 2, by1 - BOX_WALL - 1, zb - 2, USB_W / 2, by1 + 1, zb - 2 + USB_H))
    # cable slot in the front wall (towards the clock), open at the top
    shell = shell - M(box(-8, by0 - 1, T + BOX_H - 10, 8, by0 + BOX_WALL + 1, T + BOX_H + 1))
    # screw ears for the lid
    for sx in (-1, 1):
        ex = sx * (iw / 2 + BOX_WALL + 4)
        ear = M(box(ex - 4, (by0 + by1) / 2 - 5, T + BOX_H - 6, ex + 4, (by0 + by1) / 2 + 5, T + BOX_H))
        ear = ear + M(box(min(ex, sx * (iw / 2 + BOX_WALL)) - 0.01, (by0 + by1) / 2 - 5, T + BOX_H - 6,
                          max(ex, sx * (iw / 2 + BOX_WALL)) + 0.01, (by0 + by1) / 2 + 5, T + BOX_H))
        shell = shell + ear - M(cyl_z(ex, (by0 + by1) / 2, 2.6, T + BOX_H - 6.5, T + BOX_H + 1))
    part = part + shell
    # keep the space of the clock itself free (it leans on the bracket)
    clock = box(-100, -20, 0, 100, 0, 200)
    clock.apply_transform(trimesh.transformations.rotation_matrix(math.radians(-TILT), [1, 0, 0]))
    clock.apply_translation([0, 0, -floor])
    part = part - M(clock)
    stand = fp.to_trimesh(part)

    # lid, printed flat: plate with the ears and a lip that fits into the box
    lid = M(box(bx0, by0, 0, bx1, by1, 2.0))
    for sx in (-1, 1):
        ex = sx * (iw / 2 + BOX_WALL + 4)
        lid = lid + M(box(min(ex - 4, sx * (iw / 2)), (by0 + by1) / 2 - 5, 0, max(ex + 4, sx * (iw / 2)), (by0 + by1) / 2 + 5, 2.0))
        lid = lid - M(cyl_z(ex, (by0 + by1) / 2, HOLE, -1, 3))
    lip = M(box(-iw / 2 + 0.3, by0 + BOX_WALL + 0.3, 2.0, iw / 2 - 0.3, by1 - BOX_WALL - 0.3, 4.0)) - \
          M(box(-iw / 2 + 1.5, by0 + BOX_WALL + 1.5, 1.9, iw / 2 - 1.5, by1 - BOX_WALL - 1.5, 4.1))
    # the lip must leave the cable slot and the USB opening free: only along the long sides
    lip = lip - M(box(-9, by0, 1.9, 9, by0 + BOX_WALL + 2, 4.1)) - M(box(-USB_W / 2 - 1, by1 - BOX_WALL - 2, 1.9, USB_W / 2 + 1, by1, 4.1))
    lid = fp.to_trimesh(lid + lip)
    lid.apply_translation([0, -(by0 + by1) / 2 - 60, 0])

    stand.export(out / "fuss_mit_nodemcu_box.stl")
    lid.export(out / "deckel.stl")
    scene = trimesh.Scene()
    scene.add_geometry(stand, node_name="Fuss")
    scene.add_geometry(lid, node_name="Deckel")
    scene.export(out / "fuss_und_deckel.3mf")
    print("stand", [round(v, 1) for v in stand.extents], stand.is_watertight,
          "lid", [round(v, 1) for v in lid.extents], lid.is_watertight)


if __name__ == "__main__":
    main(sys.argv[1])
