"""
Foot with NodeMCU (Amica v2) compartment for the 12-screw variant.

A hollow rectangular block, as wide as the clock, is screwed to the 4 bottom screws of the
clock (from inside the block through the back plate into the faceplate posts, M3 x 16).
It is low on the left and higher on the right around the NodeMCU. Its front face is tilted, so the clock leans back by TILT degrees. The block is open at the
bottom; a bottom plate with 4 stand-offs for the NodeMCU closes it with 4 M3 screws.

  - micro USB opening in the back wall, on the right (seen from the front)
  - notch in the front wall on the right for the LED cable coming out of the back plate
  - print the foot upside down (flat top on the bed), the plate flat: no supports needed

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
W = 187.12                          # as wide as the clock
H_LOW = 14.0                        # height of the foot on the left (only the screws inside)
H = 22.0                            # height on the right, around the NodeMCU and the cable
X_STEP = 36.0                       # the higher part starts here (seen from the front: right of it)
D = 70.0                            # depth on the table
R = 0.0                             # rounding of the back top edge (0 = square, easier to print)
FW, WALL = 3.5, 2.4                 # front wall (screws), other walls
PLATE = 2.0
HALF_X = 86.6
SCREW_X = (-HALF_X, -HALF_X / 3, HALF_X / 3, HALF_X)
SCREW_V = 89.305 - 82.35            # bottom holes above the bottom edge of the clock
HOLE = 3.4

# NodeMCU Amica v2: 49 x 26 mm, mounting holes d3 about 43 x 21 mm apart
BOARD_L, BOARD_W = 49.0, 26.0
HOLES_L, HOLES_W = 43.0, 21.0
BOARD_X = 55.0                      # centre of the board (right side, seen from the front)
STANDOFF = 9.0                      # room for header pins under the board
USB_W, USB_H, USB_R = 11.5, 8.0, 3.0   # fits the overmould of most micro USB cables
USB_ABOVE_PCB = 1.3                 # centre of the micro USB socket above the board top

TAN = math.tan(math.radians(TILT))
COS = math.cos(math.radians(TILT))


def M(mesh):
    return fp.to_manifold(mesh)


def box(x0, y0, z0, x1, y1, z1):
    return trimesh.creation.box(bounds=[[x0, y0, z0], [x1, y1, z1]])


def cyl_z(x, y, d, z0, z1, sections=64):
    c = trimesh.creation.cylinder(radius=d / 2, height=z1 - z0, sections=sections)
    c.apply_translation([x, y, (z0 + z1) / 2])
    return c


def extrude_yz(poly, x0, x1):
    """Extrude a polygon in the (y, z) plane along x."""
    m = trimesh.creation.extrude_polygon(poly, x1 - x0)
    m.apply_transform(np.array([[0, 0, 1, x0], [1, 0, 0, 0], [0, 1, 0, 0], [0, 0, 0, 1]], float))
    return m


def rounded_top_back(poly, r):
    if r <= 0:
        return poly
    clip = shapely.box(-50, -50, D, H).buffer(-r, join_style="round").buffer(r, join_style="round")
    return poly.intersection(clip)


def to_world(m):
    """Clock frame (y = backwards from the back plate, z = up along the clock) to the table."""
    m.apply_transform(trimesh.transformations.rotation_matrix(math.radians(-TILT), [1, 0, 0]))
    return m


def main(out):
    out = Path(out)
    out.mkdir(parents=True, exist_ok=True)

    f0 = FW / COS
    xi = W / 2 - WALL

    def profiles(h):
        o = rounded_top_back(shapely.Polygon([(0, 0), (h * TAN, h), (D, h), (D, 0)]), R)
        i = shapely.Polygon([(f0 - 2 * TAN, -2), (f0 + (h - WALL) * TAN, h - WALL), (D - WALL, h - WALL), (D - WALL, -2)])
        if R > WALL:
            i = i.intersection(shapely.box(-50, -50, D - WALL, h - WALL).buffer(-(R - WALL)).buffer(R - WALL))
        return o, i

    # stepped block: low on the left, high on the right
    o_lo, i_lo = profiles(H_LOW)
    o_hi, i_hi = profiles(H)
    outer_m = M(extrude_yz(o_lo, -W / 2, X_STEP + 1)) + M(extrude_yz(o_hi, X_STEP, W / 2))
    cavity = M(extrude_yz(i_lo, -xi, xi)) + M(extrude_yz(i_hi, X_STEP + WALL, xi))
    body = outer_m - cavity

    # pillars for the bottom plate screws (full height, so they print without supports)
    tabs = [(-60.0, "back"), (15.0, "back"), (-57.0, "front"), (57.0, "front")]
    tab_xy = []
    for x, side in tabs:
        if side == "back":
            y0, y1 = D - WALL - 10, D
        else:
            y0, y1 = 0, f0 + 2 * TAN + 10
        p = M(box(x - 4.5, y0, PLATE, x + 4.5, y1, H)) ^ outer_m
        body = body + p
        tab_xy.append((x, D - WALL - 5 if side == "back" else y1 - 5))
    for x, y in tab_xy:
        body = body - M(cyl_z(x, y, 2.6, PLATE - 1, PLATE + 10))

    # screw holes to the clock and the cable notch, in the clock frame
    holes = None
    for x in SCREW_X:
        c = trimesh.creation.cylinder(radius=HOLE / 2, height=FW + 4, sections=64)
        c.apply_transform(trimesh.transformations.rotation_matrix(math.pi / 2, [1, 0, 0]))
        c.apply_translation([x, FW / 2, SCREW_V])
        holes = M(c) if holes is None else holes + M(c)
    # cable notch, open to the top: the cable leaves the back plate higher than the foot
    notch = box(74.0, -1, 10.0, xi, FW + 1, 40.0)
    body = body - M(to_world(fp.to_trimesh(holes))) - M(to_world(notch))

    # micro USB opening in the back wall: rounded, centred on the socket
    zc = PLATE + STANDOFF + 1.6 + USB_ABOVE_PCB
    hole = shapely.box(-USB_W / 2 + USB_R, -USB_H / 2 + USB_R, USB_W / 2 - USB_R, USB_H / 2 - USB_R).buffer(USB_R, quad_segs=16)
    u = trimesh.creation.extrude_polygon(hole, WALL + 2)          # (x, z) polygon, extruded along +z
    u.apply_transform(np.array([[1, 0, 0, BOARD_X], [0, 0, 1, D - WALL - 1], [0, 1, 0, zc], [0, 0, 0, 1]], float))
    body = body - M(u)
    foot = fp.to_trimesh(body)

    # bottom plate with stand-offs; sits inside the walls, flush with the bottom
    c = 0.3
    py0, py1 = f0 + c, D - WALL - c
    plate = M(box(-xi + c, py0, 0, xi - c, py1, PLATE))
    by1 = D - WALL - 0.5                       # back edge of the board (socket), 0.5 mm from the wall
    by0 = by1 - BOARD_L
    cy = (by0 + by1) / 2
    for sx in (-1, 1):
        for sy in (-1, 1):
            x, y = BOARD_X + sx * HOLES_W / 2, cy + sy * HOLES_L / 2
            plate = plate + M(cyl_z(x, y, 6.0, PLATE - 0.1, PLATE + STANDOFF))
            plate = plate - M(cyl_z(x, y, 2.2, PLATE + 1, PLATE + STANDOFF + 1))
    for x, y in tab_xy:
        plate = plate - M(cyl_z(x, y, HOLE, -1, PLATE + 1))
        # 90 degree countersink from below (d6.4 at the bottom), M3 countersunk heads sit flush
        cone = trimesh.creation.cone(radius=3.5, height=3.5, sections=64)
        cone.apply_translation([x, y, -0.3])
        plate = plate - M(cone)
    plate_m = fp.to_trimesh(plate)

    # checks: the plate fits into the foot, the board does not hit a pillar
    assert (M(plate_m.copy()) ^ body).volume() < 1e-3, "plate collides with foot"
    board = M(box(BOARD_X - BOARD_W / 2, by0, PLATE + STANDOFF, BOARD_X + BOARD_W / 2, by1, PLATE + STANDOFF + 1.6 + 5.5))
    assert (board ^ body).volume() < 1e-3, "board collides with foot"

    plate_print = plate_m.copy()
    plate_print.apply_translation([0, -D - 15, 0])
    foot_print = foot.copy()
    foot_print.apply_transform(trimesh.transformations.rotation_matrix(math.pi, [1, 0, 0]))
    foot_print.apply_translation([0, 0, -foot_print.bounds[0][2]])

    for f in out.glob("*"):
        f.unlink()
    foot_print.export(out / "fuss.stl")
    plate_print.export(out / "bodenplatte.stl")
    scene = trimesh.Scene()
    scene.add_geometry(foot_print, node_name="Fuss")
    scene.add_geometry(plate_print, node_name="Bodenplatte")
    scene.export(out / "fuss_und_bodenplatte.3mf")
    # assembled, for previews
    asm = trimesh.util.concatenate([foot, plate_m])
    asm.export("/tmp/fuss_assembled.stl")
    print("foot", [round(v, 1) for v in foot.extents], foot.is_watertight, foot.body_count,
          "plate", [round(v, 1) for v in plate_m.extents], plate_m.is_watertight)


if __name__ == "__main__":
    main(sys.argv[1])
