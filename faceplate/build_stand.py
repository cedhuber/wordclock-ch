"""
Foot with room for the NodeMCU (Amica v2), a 5 x 7 cm perfboard and a USB-C module.

A hollow rectangular block, as wide as the clock, is screwed to the 4 bottom screws of the
clock (from inside the block through the back plate into the faceplate posts, M3 x 16).
Its front face is tilted, so the clock leans back by TILT degrees. The block is open at the
bottom; a bottom plate that carries all the electronics closes it with 4 M3 screws.

  - opening for the USB-C module in the back wall on the right (seen from the front)
  - notch in the front wall on the right for the LED cable coming out of the back plate
  - the NodeMCU is mounted upside down: components to the plate, pins up and cut to about
    3 mm, otherwise they hit the top. On the left. Its micro USB socket is only reachable with the bottom plate taken off (flashing).
  - print the foot upside down (flat top on the bed), the plate flat: no supports needed

  python build_stand.py ../print/fuss/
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
H = 16.0                            # height of the foot (11.6 mm clear above the plate)
D = 70.0                            # depth on the table
R = 0.0                             # rounding of the back top edge (0 = square, easier to print)
FW, WALL = 3.5, 2.4                 # front wall (screws), other walls
PLATE = 2.0
HALF_X = 86.6
SCREW_X = (-HALF_X, -HALF_X / 3, HALF_X / 3, HALF_X)
SCREW_V = 89.305 - 82.35            # bottom holes above the bottom edge of the clock
HOLE = 3.4

# NodeMCU Amica v2: 49 x 26 mm, mounting holes d3 about 43 x 21 mm apart, upside down
BOARD_L, BOARD_W = 49.0, 26.0
HOLES_L, HOLES_W = 43.0, 21.0
BOARD_X = -76.3                     # centre of the board (left side, seen from the front)
BOARD_Y1 = 57.2                     # back edge, in front of the pillar
STANDOFF = 4.0                      # room for the components (ESP module 3.3 mm) below the board
STANDOFF_D = 4.8                    # slim, the ESP module is only 2.5 mm away from the holes
PIN_HEADER = 5.6                    # plastic 2.5 + pins cut to 3 mm above the board

# Perfboard 70 x 50 mm, mounting holes 63.5 x 40 mm apart
PERF_L, PERF_W = 70.0, 50.0
PERF_HL, PERF_HW = 63.5, 40.0
PERF_X, PERF_Y = -17.1, 33.0        # centre
PERF_NOTCH = (8.5, 1.0)             # filed off the back right corner, for the pillar
PERF_STANDOFF = 3.0                 # room for the solder side
CAP_D, CAP_L = 9.0, 18.0            # capacitor lying right of the perfboard

# USB-C module 20 x 14 x 1.5 mm, socket flush with the front edge. Holes d2.5, 15 mm apart
# (17.5 outside, 12.5 inside), their centres about 2.5 mm behind the front edge.
USB_X = 55.0
USB_PCB_W, USB_PCB_L, USB_PCB_T = 20.0, 14.0, 1.5
USB_HOLES, USB_HOLE_Y = 15.0, 2.5
USB_STANDOFF = 2.8
USB_SOCKET = 3.2                    # height of the socket
USB_W, USB_H, USB_R = 11.5, 8.0, 3.0   # opening in the back wall
USB_Z = 7.9                         # its centre above the table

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

    outer = rounded_top_back(shapely.Polygon([(0, 0), (H * TAN, H), (D, H), (D, 0)]), R)
    f0 = FW / COS
    inner = shapely.Polygon([(f0 - 2 * TAN, -2), (f0 + (H - WALL) * TAN, H - WALL),
                             (D - WALL, H - WALL), (D - WALL, -2)])
    if R > WALL:
        inner = inner.intersection(shapely.box(-50, -50, D - WALL, H - WALL).buffer(-(R - WALL)).buffer(R - WALL))
    xi = W / 2 - WALL
    outer_m = M(extrude_yz(outer, -W / 2, W / 2))
    body = outer_m - M(extrude_yz(inner, -xi, xi))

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
    # cable notch, open to the top: the cable comes from the back plate above the foot
    notch = box(70.0, -1, 9.0, 83.0, FW + 1, 40.0)     # beside the corner screw, so it keeps its wall
    body = body - M(to_world(fp.to_trimesh(holes))) - M(to_world(notch))

    # USB-C opening in the back wall: rounded, centred on the socket
    assert abs(PLATE + USB_STANDOFF + USB_PCB_T + USB_SOCKET / 2 - USB_Z) < 0.1
    zc = USB_Z
    hole = shapely.box(-USB_W / 2 + USB_R, -USB_H / 2 + USB_R, USB_W / 2 - USB_R, USB_H / 2 - USB_R).buffer(USB_R, quad_segs=16)
    u = trimesh.creation.extrude_polygon(hole, WALL + 2)          # (x, z) polygon, extruded along +z
    u.apply_transform(np.array([[1, 0, 0, USB_X], [0, 0, 1, D - WALL - 1], [0, 1, 0, zc], [0, 0, 0, 1]], float))
    body = body - M(u)
    foot = fp.to_trimesh(body)

    # bottom plate with stand-offs; sits inside the walls, flush with the bottom
    c = 0.3
    py0, py1 = f0 + c, D - WALL - c
    plate = M(box(-xi + c, py0, 0, xi - c, py1, PLATE))
    by1 = D - WALL - 0.5                       # back edge of the USB-C module, 0.5 mm from the wall
    by0 = BOARD_Y1 - BOARD_L
    cy = (by0 + BOARD_Y1) / 2
    for sx in (-1, 1):
        for sy in (-1, 1):
            x, y = BOARD_X + sx * HOLES_W / 2, cy + sy * HOLES_L / 2
            plate = plate + M(cyl_z(x, y, STANDOFF_D, PLATE - 0.1, PLATE + STANDOFF))
            plate = plate - M(cyl_z(x, y, 2.2, 0.8, PLATE + STANDOFF + 1))
            x, y = PERF_X + sx * PERF_HL / 2, PERF_Y + sy * PERF_HW / 2
            plate = plate + M(cyl_z(x, y, 6.0, PLATE - 0.1, PLATE + PERF_STANDOFF))
            plate = plate - M(cyl_z(x, y, 2.2, 0.8, PLATE + PERF_STANDOFF + 1))
    # USB-C module: two screw posts, a support behind the socket and a cradle that takes the
    # force of plugging in (stops at the board top, so the solder pads stay free)
    uz = PLATE + USB_STANDOFF
    ux0, ux1 = USB_X - USB_PCB_W / 2, USB_X + USB_PCB_W / 2
    uy0 = by1 - USB_PCB_L
    plate = plate + M(box(ux0, uy0 + 3.5, PLATE - 0.1, ux1, uy0 + 5.5, uz))
    plate = plate + M(box(ux0 + 3, uy0 - 2.7, PLATE - 0.1, ux1 - 3, uy0 - 0.2, uz + USB_PCB_T))
    for x0, x1 in ((ux0 - 2.2, ux0 - 0.2), (ux1 + 0.2, ux1 + 2.2)):
        plate = plate + M(box(x0, uy0, PLATE - 0.1, x1, by1, uz + USB_PCB_T))
    for sx in (-1, 1):
        x, y = USB_X + sx * USB_HOLES / 2, by1 - USB_HOLE_Y
        plate = plate + M(cyl_z(x, y, 4.6, PLATE - 0.1, uz))
        plate = plate - M(cyl_z(x, y, 1.7, 0.8, uz + 1))
    for x, y in tab_xy:
        plate = plate - M(cyl_z(x, y, HOLE, -1, PLATE + 1))
        # 90 degree countersink from below (d6.4 at the bottom), M3 countersunk heads sit flush
        cone = trimesh.creation.cone(radius=3.5, height=3.5, sections=64)
        cone.apply_translation([x, y, -0.3])
        plate = plate - M(cone)
    plate_m = fp.to_trimesh(plate)

    # checks: the plate fits into the foot, the board does not hit a pillar
    assert (M(plate_m.copy()) ^ body).volume() < 1e-3, "plate collides with foot"
    pz, fz = PLATE + PERF_STANDOFF, PLATE + STANDOFF
    parts = {
        "nodemcu": box(BOARD_X - BOARD_W / 2, by0, fz, BOARD_X + BOARD_W / 2, BOARD_Y1, fz + 1.6 + PIN_HEADER),
        "nodemcu components": box(BOARD_X - 8, by0, fz - 3.3, BOARD_X + 8, BOARD_Y1, fz),
        "perfboard": box(PERF_X - PERF_L / 2, PERF_Y - PERF_W / 2, pz, PERF_X + PERF_L / 2, PERF_Y + PERF_W / 2, pz + 1.6),
        "perfboard parts": box(PERF_X - PERF_L / 2 + 6, PERF_Y - 20, pz + 1.6, PERF_X + PERF_L / 2 - 6, PERF_Y + 20, pz + 8),
        "capacitor": box(PERF_X + PERF_L / 2 + 1, PERF_Y - CAP_D / 2, PLATE + 1, PERF_X + PERF_L / 2 + 1 + CAP_L, PERF_Y + CAP_D / 2, PLATE + 1 + CAP_D),
        "usb-c module": box(ux0, uy0, uz, ux1, by1, uz + USB_PCB_T),
        "usb-c socket": box(USB_X - 4.5, uy0 + 5, uz + USB_PCB_T, USB_X + 4.5, by1, uz + USB_PCB_T + USB_SOCKET),
    }
    x, y = PERF_X + PERF_L / 2, PERF_Y + PERF_W / 2
    parts["perfboard"] = fp.to_trimesh(M(parts["perfboard"]) - M(box(x - PERF_NOTCH[0], y - PERF_NOTCH[1], 0, x + 1, y + 1, H)))
    names = list(parts)
    for i, n in enumerate(names):
        for other, m in [("foot", body), ("plate", M(plate_m.copy()))] + [(k, M(parts[k].copy())) for k in names[i + 1:]]:
            v = (M(parts[n].copy()) ^ m).volume()
            assert v < 1e-3, f"{n} collides with {other}: {v:.2f} mm3"
    # heads of the 4 clock screws (M3 socket head: d5.5 x 3) must not touch the electronics
    for x in SCREW_X:
        head = trimesh.creation.cylinder(radius=2.75, height=3, sections=32)
        head.apply_transform(trimesh.transformations.rotation_matrix(math.pi / 2, [1, 0, 0]))
        head.apply_translation([x, FW + 1.5, SCREW_V])
        head = M(to_world(head))
        for n in names:
            assert (head ^ M(parts[n].copy())).volume() < 1e-3, f"clock screw {x} hits {n}"

    plate_print = plate_m.copy()
    plate_print.apply_translation([0, -D - 15, 0])
    foot_print = foot.copy()
    foot_print.apply_transform(trimesh.transformations.rotation_matrix(math.pi, [1, 0, 0]))
    foot_print.apply_translation([0, 0, -foot_print.bounds[0][2]])

    foot_print.export(out / "fuss.stl")
    plate_print.export(out / "bodenplatte.stl")
    scene = trimesh.Scene()
    scene.add_geometry(foot_print, node_name="Fuss")
    scene.add_geometry(plate_print, node_name="Bodenplatte")
    scene.export(out / "fuss_und_bodenplatte.3mf")
    # assembled, for previews
    asm = trimesh.util.concatenate([foot, plate_m])
    asm.export("/tmp/fuss_assembled.stl")
    foot.export("/tmp/fuss_foot.stl")
    plate_m.export("/tmp/fuss_plate.stl")
    for n, m in parts.items():
        m.export(f"/tmp/fuss_part_{n.replace(' ', '_')}.stl")
    print("foot", [round(v, 1) for v in foot.extents], foot.is_watertight, foot.body_count,
          "plate", [round(v, 1) for v in plate_m.extents], plate_m.is_watertight)


if __name__ == "__main__":
    main(sys.argv[1])
