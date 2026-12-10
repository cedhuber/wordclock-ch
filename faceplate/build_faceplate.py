"""
Builds the Swiss German faceplate from johniak's original faceplate STL.

Keeps the original frame, light grid and screw posts (everything above the 2 mm front),
replaces the letters in the 2 mm front with the grid from esp/wordclock/src/SwissTime.h,
and creates the letter inlays (0-1.2 mm and 1.2-1.6 mm) like the original.

Usage:
  pip install trimesh manifold3d shapely matplotlib numpy networkx lxml
  python build_faceplate.py Word_clock_faceplate.stl out_dir
  python build_faceplate.py Word_clock_faceplate.stl out_dir 0.4   (only white PLA: one 0.4 mm letter layer)
"""
import re
import sys
from pathlib import Path

import manifold3d as mf
import numpy as np
import shapely
import trimesh
from matplotlib.font_manager import FontProperties
from matplotlib.textpath import TextPath
from shapely.geometry import Polygon
from shapely.ops import unary_union

HERE = Path(__file__).resolve().parent
HEADER = HERE.parent / "esp" / "wordclock" / "src" / "SwissTime.h"

# Measured from the original faceplate (mm). The plate is modelled face down:
# z = 0 is the visible front, column 0 is at high x, row 0 at high y.
CELL_X0, CELL_Y0 = 12.5, 12.5
CELL_W, CELL_H = 13.05, 13.51
PITCH_X, PITCH_Y = 13.5545, 14.01
COLS, ROWS = 12, 11
FRONT = 2.0          # thickness of the front with the letter holes
INLAY_SPLIT = 1.2    # lower inlay 0-1.2, upper inlay 1.2-1.6 (as in the original)
INLAY_TOP = 1.6

CAP_HEIGHT = 9.0     # height of a capital letter (original: ~10.3, smaller to fit Ä Ö Ü)
FONT = FontProperties(family="DejaVu Sans", weight="normal")
DOT_DIAMETER = 3.0


def read_grid():
    text = HEADER.read_text(encoding="utf-8")
    block = re.search(r"GRID\[\d+\]\s*=\s*\{(.*?)\};", text, re.S).group(1)
    rows = re.findall(r'"([^"]+)"', block)
    assert len(rows) == ROWS and all(len(r) == COLS for r in rows), rows
    return rows


def glyph_polygon(ch):
    if ch == "·":
        return shapely.Point(0, 0).buffer(DOT_DIAMETER / 2, 32)
    ref = TextPath((0, 0), "H", size=100, prop=FONT).get_extents()
    scale = CAP_HEIGHT / ref.height
    path = TextPath((0, 0), ch, size=100, prop=FONT)
    rings = [Polygon(p * scale) for p in path.to_polygons() if len(p) >= 3]
    # even-odd fill: outer contours minus counters
    shape = Polygon()
    for ring in sorted(rings, key=lambda r: -abs(r.area)):
        ring = ring.buffer(0)
        shape = shape.symmetric_difference(ring)
    # centre horizontally on the glyph, vertically on the capital letter box
    minx, _, maxx, _ = shape.bounds
    shape = shapely.affinity.translate(shape, -(minx + maxx) / 2, -CAP_HEIGHT / 2)
    # letters with umlaut dots move down a little so the dots stay inside the cell
    if ch in "ÄÖÜ":
        shape = shapely.affinity.translate(shape, 0, -0.9)
    # mirror, because the plate is printed face down
    return shapely.affinity.scale(shape, xfact=-1, origin=(0, 0))


def cell_center(row, col):
    x = CELL_X0 + CELL_W / 2 + (COLS - 1 - col) * PITCH_X
    y = CELL_Y0 + CELL_H / 2 + (ROWS - 1 - row) * PITCH_Y
    return x, y


def letters_2d(grid):
    shapes = []
    for r, row in enumerate(grid):
        for c, ch in enumerate(row):
            x, y = cell_center(r, c)
            shapes.append(shapely.affinity.translate(glyph_polygon(ch), x, y))
    return unary_union(shapes)


def extrude(geom, z0, z1):
    polys = list(geom.geoms) if hasattr(geom, "geoms") else [geom]
    meshes = []
    for p in polys:
        m = trimesh.creation.extrude_polygon(p, z1 - z0)
        m.apply_translation([0, 0, z0])
        meshes.append(m)
    return trimesh.util.concatenate(meshes)


def to_manifold(mesh):
    return mf.Manifold(mf.Mesh(vert_properties=np.asarray(mesh.vertices, np.float32),
                               tri_verts=np.asarray(mesh.faces, np.uint32)))


def to_trimesh(man):
    m = man.to_mesh()
    return trimesh.Trimesh(vertices=m.vert_properties[:, :3], faces=m.tri_verts)


# Extra screw posts: copies of the original corner post, two more on every side,
# evenly spaced between the corners (in the channel between rim and light grid).
EXTRA_POSTS = False
EXTRA_POSTS_SIDES = ("top", "bottom")  # left/right: the LED row cables run there


def add_posts(plate, body):
    (minx, miny, _), (maxx, maxy, maxz) = body.bounds
    cx0, cy0 = (minx + maxx) / 2, (miny + maxy) / 2
    # corner post centres, measured from the original (relative to the plate centre)
    left, right, bottom, top = -86.5, 86.7, -82.35, 82.25
    corner = (cx0 + left, cy0 + bottom)
    cyl = trimesh.creation.cylinder(radius=3.4, height=maxz - FRONT + 0.2, sections=96)
    cyl.apply_translation([corner[0], corner[1], FRONT + (maxz - FRONT) / 2])
    post = to_manifold(body) ^ to_manifold(cyl)
    spots = []
    for f in (1 / 3, 2 / 3):
        x = left + (right - left) * f
        # left/right: in the middle of a LED row (row centres are a multiple of PITCH_Y
        # from the plate centre), as far as possible from the cables between the rows
        y = (cy0 - (CELL_Y0 + CELL_H / 2 + 5 * PITCH_Y)) + (2 if f > 0.5 else -2) * PITCH_Y
        for side, spot in (("bottom", (x, bottom)), ("top", (x, top)), ("left", (left, y)), ("right", (right, y))):
            if side in EXTRA_POSTS_SIDES:
                spots.append(spot)
    for x, y in spots:
        plate = plate + post.translate([cx0 + x - corner[0], cy0 + y - corner[1], 0])
    return plate


# Recessed back: a taller outer rim around the original one, so the back plate
# (same size as the original faceplate) sits inside it instead of on top.
LID_RECESS = False
BACK_THICKNESS = 3.0   # johniak's back plate
LID_CLEARANCE = 0.4    # gap between back plate and the new rim, per side
LID_WALL = 2.0
LID_EXTRA = 0.0        # make the rim this much taller than the back plate


def add_lid_rim(plate, body):
    (minx, miny, _), (maxx, maxy, maxz) = body.bounds
    top = maxz + BACK_THICKNESS + LID_EXTRA
    c, w = LID_CLEARANCE, LID_WALL
    outer = trimesh.creation.box(bounds=[[minx - c - w, miny - c - w, 0], [maxx + c + w, maxy + c + w, top]])
    inner = trimesh.creation.box(bounds=[[minx - c, miny - c, FRONT], [maxx + c, maxy + c, top + 1]])
    return plate + (to_manifold(outer) - to_manifold(inner))


def main(src, out, white=None, extra_posts=None, sides=None):
    global EXTRA_POSTS, EXTRA_POSTS_SIDES
    if extra_posts is not None:
        EXTRA_POSTS = extra_posts
    if sides is not None:
        EXTRA_POSTS_SIDES = sides
    out = Path(out)
    out.mkdir(parents=True, exist_ok=True)
    grid = read_grid()

    original = trimesh.load(src)
    original.merge_vertices()
    body = max(original.split(only_watertight=False), key=lambda p: len(p.faces))
    (minx, miny, _), (maxx, maxy, _) = body.bounds

    plate = to_manifold(body)
    plate = plate + to_manifold(trimesh.creation.box(bounds=[[minx, miny, 0], [maxx, maxy, FRONT]]))

    text = letters_2d(grid)
    plate = plate - to_manifold(extrude(text, -0.5, FRONT + 0.05))
    if EXTRA_POSTS:
        plate = add_posts(plate, body)
    if LID_RECESS:
        plate = add_lid_rim(plate, body)
    plate_mesh = to_trimesh(plate)

    if white is not None:
        # Single-material letters: only a thin white layer at the front, the rest of
        # each letter stays open so more light gets through.
        inlay = extrude(text, 0, white)
        name = f"faceplate_ch_letters_0-{white:g}mm.stl"
        plate_mesh.export(out / "faceplate_ch_body.stl")
        inlay.export(out / name)
        scene = trimesh.Scene()
        scene.add_geometry(plate_mesh, node_name="Rahmen")
        scene.add_geometry(inlay, node_name=f"Buchstaben weiss 0-{white:g}mm")
        scene.export(out / "faceplate_ch.3mf")
        print("plate watertight:", plate_mesh.is_watertight)
        return

    inlay_low = extrude(text, 0, INLAY_SPLIT)
    inlay_high = extrude(text, INLAY_SPLIT, INLAY_TOP)

    plate_mesh.export(out / "faceplate_ch_body.stl")
    inlay_low.export(out / "faceplate_ch_letters_0-1.2mm.stl")
    inlay_high.export(out / "faceplate_ch_letters_1.2-1.6mm.stl")

    scene = trimesh.Scene()
    scene.add_geometry(plate_mesh, node_name="Rahmen")
    scene.add_geometry(inlay_low, node_name="Buchstaben 0-1.2mm")
    scene.add_geometry(inlay_high, node_name="Buchstaben 1.2-1.6mm")
    scene.export(out / "faceplate_ch.3mf")
    print("plate watertight:", plate_mesh.is_watertight, "volume:", round(plate_mesh.volume, 1))


if __name__ == "__main__":
    # optional third argument: thickness in mm of a single white letter layer
    # optional --posts: two extra screw posts at the top and at the bottom
    #          --posts-all: two extra screw posts on every side
    args = [a for a in sys.argv[1:] if not a.startswith("--posts")]
    allsides = "--posts-all" in sys.argv
    main(args[0], args[1], float(args[2]) if len(args) > 2 and args[2] != "-" else None,
         ("--posts" in sys.argv or allsides) or None,
         ("top", "bottom", "left", "right") if allsides else None)
