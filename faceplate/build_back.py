"""
Back plate (johniak's original, obj_2_Body1.stl) with 4 extra screw holes that match
the extra screw posts of the faceplate (two more at the top and at the bottom).

  python build_back.py obj_2_Body1.stl print/mit-8-schrauben/rueckwand_8_loecher.stl
"""
import sys

import trimesh

import build_faceplate as fp

HALF_X, HALF_Y = 86.6, 82.35   # corner holes, relative to the plate centre
HOLE_D = 3.3                    # same as the original holes
RIBS = True                     # stiffening ribs on the outside, along the left and right edge
RIB_X, RIB_LEN, RIB_W, RIB_H = 81.0, 152.0, 2.0, 5.0


def main(src, out):
    back = trimesh.load(src)
    (minx, miny, minz), (maxx, maxy, maxz) = back.bounds
    cx, cy = (minx + maxx) / 2, (miny + maxy) / 2
    plate = fp.to_manifold(back)
    spots = []
    for f in (-1 / 3, 1 / 3):  # evenly between the corners, like the faceplate posts
        spots += [(HALF_X * f, -HALF_Y), (HALF_X * f, HALF_Y)]  # top and bottom only
    for x, y in spots:
        c = trimesh.creation.cylinder(radius=HOLE_D / 2, height=maxz - minz + 2, sections=64)
        c.apply_translation([cx + x, cy + y, (minz + maxz) / 2])
        plate = plate - fp.to_manifold(c)
    if RIBS:
        # The outside is the flat face at minz (the strip guides are on the other side).
        for sx in (-1, 1):
            rib = trimesh.creation.box(bounds=[[cx + sx * RIB_X - RIB_W / 2, cy - RIB_LEN / 2, minz - RIB_H],
                                               [cx + sx * RIB_X + RIB_W / 2, cy + RIB_LEN / 2, minz + 0.5]])
            plate = plate + fp.to_manifold(rib)
    m = fp.to_trimesh(plate)
    m.apply_translation([-minx, -miny, -minz])
    m.export(out)
    print("watertight:", m.is_watertight, "size:", [round(v, 1) for v in m.extents])


if __name__ == "__main__":
    main(sys.argv[1], sys.argv[2])
