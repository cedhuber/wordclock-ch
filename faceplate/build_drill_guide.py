"""
Drill guides for the extra screw holes in an existing back plate (12-screw variant).
Two strips, each with the two corner holes (put screws or 3 mm drill bits through them
into the existing corner holes) and the two new holes in between.

  A: top and bottom edge (corner holes 173.2 mm apart, new holes at +-28.87 mm)
  B: left and right edge (corner holes 164.7 mm apart, new holes at +-28.02 mm,
     the middle of LED rows 4 and 8)

  python build_drill_guide.py print/mit-12-schrauben/bohrschablone.3mf
"""
import sys

import shapely
import trimesh
from matplotlib.textpath import TextPath

import build_faceplate as fp

HALF_X, HALF_Y = 86.6, 82.35          # corner holes of the back plate, from its centre
NEW_X = HALF_X / 3                     # like build_back.py
NEW_Y = 2 * fp.PITCH_Y                 # middle of a LED row
WIDTH, THICK, MARGIN = 12.0, 3.0, 6.0
PIN_D, MARK_D = 3.4, 3.2


def strip(half, new, label):
    length = 2 * (half + MARGIN)
    plate = fp.to_manifold(trimesh.creation.box(bounds=[[-length / 2, -WIDTH / 2, 0], [length / 2, WIDTH / 2, THICK]]))
    for x, d in ((-half, PIN_D), (half, PIN_D), (-new, MARK_D), (new, MARK_D)):
        c = trimesh.creation.cylinder(radius=d / 2, height=THICK + 2, sections=64)
        c.apply_translation([x, 0, THICK / 2])
        plate = plate - fp.to_manifold(c)
    # centre line and label, engraved 0.6 mm into the top
    tick = trimesh.creation.box(bounds=[[-0.4, -WIDTH / 2 - 1, THICK - 0.6], [0.4, WIDTH / 2 + 1, THICK + 1]])
    plate = plate - fp.to_manifold(tick)
    path = TextPath((0, 0), label, size=5, prop=fp.FONT)
    shape = shapely.unary_union([shapely.Polygon(p).buffer(0) for p in path.to_polygons() if len(p) >= 3])
    rings = sorted([shapely.Polygon(p).buffer(0) for p in path.to_polygons() if len(p) >= 3], key=lambda r: -r.area)
    shape = shapely.Polygon()
    for r in rings:
        shape = shape.symmetric_difference(r)
    minx, miny, maxx, maxy = shape.bounds
    shape = shapely.affinity.translate(shape, -(minx + maxx) / 2 + (half + new) / 2, -(miny + maxy) / 2)
    plate = plate - fp.to_manifold(fp.extrude(shape, THICK - 0.6, THICK + 1))
    return fp.to_trimesh(plate)


def main(out):
    a = strip(HALF_X, NEW_X, "A oben/unten")
    b = strip(HALF_Y, NEW_Y, "B links/rechts")
    b.apply_translation([0, WIDTH + 5, 0])
    scene = trimesh.Scene()
    scene.add_geometry(a, node_name="A oben-unten")
    scene.add_geometry(b, node_name="B links-rechts")
    scene.export(out)
    trimesh.util.concatenate([a, b]).export(out.replace(".3mf", ".stl"))
    print("A", [round(v, 1) for v in a.extents], a.is_watertight, "B", [round(v, 1) for v in b.extents], b.is_watertight)


if __name__ == "__main__":
    main(sys.argv[1])
