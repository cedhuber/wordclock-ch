"""
Back plate (johniak's original, obj_2_Body1.stl) with 8 extra screw holes that match
the 8 extra screw posts of the faceplate (two more per side).

  python build_back.py obj_2_Body1.stl print/rueckwand_12_loecher.stl
"""
import sys

import trimesh

import build_faceplate as fp

HALF_X, HALF_Y = 86.6, 82.35   # corner holes, relative to the plate centre
HOLE_D = 3.3                    # same as the original holes


def main(src, out):
    back = trimesh.load(src)
    (minx, miny, minz), (maxx, maxy, maxz) = back.bounds
    cx, cy = (minx + maxx) / 2, (miny + maxy) / 2
    plate = fp.to_manifold(back)
    spots = []
    for f in (-1 / 3, 1 / 3):  # evenly between the corners, like the faceplate posts
        spots += [(HALF_X * f, -HALF_Y), (HALF_X * f, HALF_Y), (-HALF_X, HALF_Y * f), (HALF_X, HALF_Y * f)]
    for x, y in spots:
        c = trimesh.creation.cylinder(radius=HOLE_D / 2, height=maxz - minz + 2, sections=64)
        c.apply_translation([cx + x, cy + y, (minz + maxz) / 2])
        plate = plate - fp.to_manifold(c)
    m = fp.to_trimesh(plate)
    m.apply_translation([-minx, -miny, -minz])
    m.export(out)
    print("watertight:", m.is_watertight, "size:", [round(v, 1) for v in m.extents])


if __name__ == "__main__":
    main(sys.argv[1], sys.argv[2])
